#!/usr/bin/env python3
"""Mirror The Witcher 3 graphics settings into the REDkit editor's settings.

Source: dx12user.settings (game).  Target: editoruser.settings (editor).
The game always wins.  Run by launchd whenever the settings folder changes.
"""
import datetime
import os
import re
import subprocess
import sys
import time

SETTINGS_DIR = "/Volumes/LexarSSD/Bottles/WINE11/drive_c/users/crossover/Documents/The Witcher 3"
GAME = os.path.join(SETTINGS_DIR, "dx12user.settings")
EDITOR = os.path.join(SETTINGS_DIR, "editoruser.settings")
LOG = os.path.expanduser("~/Library/Logs/redkit-settings-sync.log")

SYNC_SECTIONS = {"Rendering", "PostProcess", "LevelOfDetail", "Budget", "Streaming/Textures", "Foliage"}
SYNC_PREFIXES = ("Rendering/",)
# Keys the editor keeps for itself even inside a synced section.
KEEP_EDITOR_KEYS = {"Rendering": {"ShouldDetectEditorGraphicsPreset"}}

SECTION_RE = re.compile(r"^\[(.+)\]$")


def log(message):
    stamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    with open(LOG, "a", encoding="utf-8") as handle:
        handle.write(f"{stamp} {message}\n")


def is_synced(section):
    return section in SYNC_SECTIONS or section.startswith(SYNC_PREFIXES)


def parse(path):
    """Return (ordered section names, {section: [(key, value), ...]})."""
    with open(path, "rb") as handle:
        text = handle.read().decode("utf-8")
    order, sections, current = [], {}, None
    for line in text.replace("\r\n", "\n").split("\n"):
        match = SECTION_RE.match(line)
        if match:
            current = match.group(1)
            if current not in sections:
                order.append(current)
                sections[current] = []
        elif current is not None and "=" in line:
            key, value = line.split("=", 1)
            sections[current].append((key, value))
        elif line.strip():
            raise ValueError(f"unexpected line in {os.path.basename(path)}: {line!r}")
    return order, sections


def editor_running():
    result = subprocess.run(["/usr/bin/pgrep", "-f", "editor.exe"], capture_output=True)
    return result.returncode == 0


def merge(game, editor_order, editor):
    """Return (new order, new sections, list of change descriptions)."""
    game_order, game_sections = game
    order = list(editor_order)
    sections = {name: list(items) for name, items in editor.items()}
    changes = []

    for name in game_order:
        if not is_synced(name):
            continue
        keep = KEEP_EDITOR_KEYS.get(name, set())
        old = dict(sections.get(name, []))
        new_items = [(k, v) for k, v in game_sections[name] if k not in keep]
        new_items += [(k, v) for k, v in sections.get(name, []) if k in keep]
        new = dict(new_items)
        for key in new:
            if key not in old:
                changes.append(f"[{name}] +{key}={new[key]}")
            elif old[key] != new[key]:
                changes.append(f"[{name}] {key}: {old[key]} -> {new[key]}")
        for key in old:
            if key not in new:
                changes.append(f"[{name}] -{key} (was {old[key]})")
        if name not in sections:
            order.append(name)
        if old != new:
            sections[name] = new_items

    for name in editor_order:
        if is_synced(name) and name not in game_sections:
            keep = KEEP_EDITOR_KEYS.get(name, set())
            kept = [(k, v) for k, v in sections[name] if k in keep]
            for key, value in sections[name]:
                if key not in keep:
                    changes.append(f"[{name}] -{key} (was {value})")
            if kept:
                sections[name] = kept
            else:
                order.remove(name)
                del sections[name]
    return order, sections, changes


def write(path, order, sections):
    lines = []
    for name in order:
        lines.append(f"[{name}]")
        lines.extend(f"{key}={value}" for key, value in sections[name])
    data = ("\r\n".join(lines) + "\r\n").encode("utf-8")
    temp = path + ".sync-tmp"
    with open(temp, "wb") as handle:
        handle.write(data)
    os.replace(temp, path)


def main():
    dry_run = "--dry-run" in sys.argv
    if not dry_run:
        time.sleep(2)  # let the game or editor finish writing
    if not (os.path.isfile(GAME) and os.path.isfile(EDITOR)):
        return 0
    if editor_running():
        log("skipped: editor.exe is running; will sync when it exits")
        return 0
    try:
        game = parse(GAME)
        editor_order, editor = parse(EDITOR)
    except (OSError, ValueError, UnicodeDecodeError) as error:
        log(f"error: {error}")
        return 1
    order, sections, changes = merge(game, editor_order, editor)
    if not changes:
        return 0
    if dry_run:
        print("\n".join(changes))
        return 0
    write(EDITOR, order, sections)
    log(f"synced {len(changes)} change(s): " + "; ".join(changes))
    return 0


if __name__ == "__main__":
    sys.exit(main())
