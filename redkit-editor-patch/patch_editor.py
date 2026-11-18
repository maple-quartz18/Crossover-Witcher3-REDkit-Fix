#!/usr/bin/env python3
"""Patch The Witcher 3 REDkit editor.exe so DLSS frame generation works in the
3D viewport under CrossOver / D3DMetal.

Three changes (see witcher3-crossover-dlssg-notes-20261115.md, section 6.3):
  1. dlssg-available   jz -> jmp, so the engine keeps DLSS-G marked as available
  2. hudless-default   DLSSGUseHudless initial value true -> false (2 bytes)
  3. reflex-mode       keep [Viewport] ReflexMode (e.g. 2 = On + Boost) while DLSS-G
                       is on, instead of forcing 1

Sites are located by byte signature, not fixed offsets, so the script keeps
working after an update as long as the surrounding code is unchanged.

Usage:
  patch_editor.py status [editor.exe]
  patch_editor.py apply  [editor.exe]
  patch_editor.py revert [editor.exe]
"""
import hashlib
import os
import re
import struct
import subprocess
import sys

DEFAULT_EXE = ("/Volumes/LexarSSD/Bottles/WINE11/drive_c/WINSteam/steamapps/common/"
               "The Witcher 3 REDkit/bin/x64_RedKit/editor.exe")

KNOWN = {
    "37a8b254da913c65706447f479780651b706c1a8b4ed3ef758aaafc004866949": "original (build 5.0.1090143)",
    "89890796f790e7db5503c342e53084c6b4f342a4114d3754c6db39058b3e1832": "dlssg + hudless only (build 5.0.1090143)",
    "defc57c38609678c8ee41bcffafa5367cac5a6c102941bfb8dd40613ce0544e7": "fully patched (build 5.0.1090143)",
}

# mov byte [rcx+1Ah],0 ; mov rbx,rcx ; cmp byte [rip+x],0 ; jz +10h ; mov byte [rcx+19h],0 ; xor al,al
AVAILABLE_RE = re.compile(
    rb"\xc6\x41\x1a\x00\x48\x8b\xd9\x80\x3d.{4}\x00([\x74\xeb])\x10\xc6\x41\x19\x00\x32\xc0", re.S)

# xor r9d,r9d ; mov dword [rsp+20h],2 ; lea r8,name ; lea rdx,group ; lea rcx,var ; call ;
# lea rax,vtbl ; mov byte [default],imm8
REGISTER_RE = re.compile(
    rb"\x45\x33\xc9\xc7\x44\x24\x20\x02\x00\x00\x00\x4c\x8d\x05(.{4})\x48\x8d\x15.{4}"
    rb"\x48\x8d\x0d.{4}\xe8.{4}\x48\x8d\x05.{4}\xc6\x05(.{4})([\x00\x01])", re.S)
# cmp dword [rip+DLSSGMode],0 ; mov eax,1 ; jg +6 ; mov eax,[rip+ReflexMode]
REFLEX_RE = re.compile(rb"\x83\x3d.{4}\x00\xb8\x01\x00\x00\x00(\x7f|\x90)(\x06|\x90)\x8b\x05", re.S)
SET_VALUE_RE = re.compile(rb"\xc6\x05(.{4})([\x00\x01])", re.S)
HUDLESS_NAME = b"DLSSGUseHudless\x00"


class PatchError(Exception):
    pass


def sections(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise PatchError("not a PE file")
    count = struct.unpack_from("<H", data, pe + 6)[0]
    table = pe + 24 + struct.unpack_from("<H", data, pe + 20)[0]
    result = []
    for index in range(count):
        vsize, rva, rsize, raw = struct.unpack_from("<IIII", data, table + 40 * index + 8)
        result.append((rva, raw, rsize))
    return result


def to_rva(secs, offset):
    for rva, raw, rsize in secs:
        if raw <= offset < raw + rsize:
            return rva + offset - raw
    raise PatchError(f"offset {offset:#x} is outside every section")


def to_offset(secs, rva):
    for start, raw, rsize in secs:
        if start <= rva < start + rsize:
            return raw + rva - start
    return None


def rip_target(secs, data, disp_offset, insn_end):
    return to_rva(secs, insn_end) + struct.unpack_from("<i", data, disp_offset)[0]


def find_sites(data):
    """Return [(name, file offset, original byte, patched byte)]."""
    secs = sections(data)
    sites = []

    matches = list(AVAILABLE_RE.finditer(data))
    if len(matches) != 1:
        raise PatchError(f"dlssg-available: expected 1 signature match, found {len(matches)}")
    sites.append(("dlssg-available", matches[0].start(1), 0x74, 0xEB))

    found = []
    for match in REGISTER_RE.finditer(data):
        name = to_offset(secs, rip_target(secs, data, match.start(1), match.start(1) + 4))
        if name is not None and data[name:name + len(HUDLESS_NAME)] == HUDLESS_NAME:
            found.append(match)
    if len(found) != 1:
        raise PatchError(f"hudless-default: expected 1 registration, found {len(found)}")
    match = found[0]
    default_rva = rip_target(secs, data, match.start(2), match.start(3) + 1)
    sites.append(("hudless-default (default)", match.start(3), 0x01, 0x00))
    value = [m for m in SET_VALUE_RE.finditer(data, match.end(), match.end() + 0x60)
             if rip_target(secs, data, m.start(1), m.start(2) + 1) == default_rva + 8]
    if len(value) != 1:
        raise PatchError(f"hudless-default: expected 1 value store, found {len(value)}")
    sites.append(("hudless-default (value)", value[0].start(2), 0x01, 0x00))

    matches = list(REFLEX_RE.finditer(data))
    if len(matches) != 1:
        raise PatchError(f"reflex-mode: expected 1 signature match, found {len(matches)}")
    sites.append(("reflex-mode (jg)", matches[0].start(1), 0x7F, 0x90))
    sites.append(("reflex-mode (disp)", matches[0].start(2), 0x06, 0x90))
    return sites


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def editor_running():
    # Match the Windows command line (backslash path), not this script's own arguments.
    result = subprocess.run(["/usr/bin/pgrep", "-if", r"x64_redkit\\editor\.exe"], capture_output=True)
    return result.returncode == 0


def describe(data, sites):
    digest = sha256(data)
    print(f"SHA-256 {digest}  {KNOWN.get(digest, 'unknown build or partially patched')}")
    for name, offset, original, patched in sites:
        byte = data[offset]
        state = "patched" if byte == patched else "original" if byte == original else f"UNEXPECTED {byte:02x}"
        print(f"  {name:28s} offset {offset:#09x}  {byte:02x}  {state}")


def write_bytes(path, data, sites, pick):
    if editor_running():
        raise PatchError("editor.exe is running; close it first")
    changed = 0
    for name, offset, original, patched in sites:
        want = pick(original, patched)
        if data[offset] not in (original, patched):
            raise PatchError(f"{name}: unexpected byte {data[offset]:02x} at {offset:#x}")
        if data[offset] != want:
            data[offset] = want
            changed += 1
    if changed:
        temp = path + ".patch-tmp"
        with open(temp, "wb") as handle:
            handle.write(data)
        os.chmod(temp, os.stat(path).st_mode)
        os.replace(temp, path)
    return changed


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in ("status", "apply", "revert"):
        print(__doc__.strip())
        return 2
    command = sys.argv[1]
    path = sys.argv[2] if len(sys.argv) > 2 else DEFAULT_EXE
    try:
        with open(path, "rb") as handle:
            data = bytearray(handle.read())
        sites = find_sites(data)
        if command == "apply":
            changed = write_bytes(path, data, sites, lambda original, patched: patched)
            print(f"apply: {changed} byte(s) changed")
        elif command == "revert":
            changed = write_bytes(path, data, sites, lambda original, patched: original)
            print(f"revert: {changed} byte(s) changed")
        describe(data, sites)
    except (OSError, PatchError, struct.error) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
