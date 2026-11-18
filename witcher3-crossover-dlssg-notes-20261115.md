# 《巫师 3》5.01c 与 REDkit：CrossOver / D3DMetal 下的修复与 DLSS 帧生成

整理日期：2026 年 11 月 15 日。记录本机 `WINE11` bottle 里《巫师 3》和 REDkit 编辑器现在生效的全部改动、各自的原因，以及重装后怎么恢复。没有实测过的判断标 `[INFERENCE]`。

原则：**不留备份，不操心还原，坏了就卸载重装，然后按第 4 节重做。**

## 1. 结论

1. **游戏**：不黑屏，DLSS 超分和 DLSS 帧生成都能开，帧生成时 Reflex 保持 On + Boost。靠一个代理 DLL 加 `witcher3.exe` 的 3 字节补丁。
2. **编辑器**：能启动，加载世界后 3D 视口里 DLSS 超分和帧生成都在工作，界面元素没有拖影，Reflex 同样保持 On + Boost。靠补丁版 comctl32、同一个代理 DLL，加 `editor.exe` 的 5 字节补丁。
3. **光追保持关闭**：光追路径会让 D3DMetal 崩溃，两边都带 `-disablert`。
4. **`-forceshadercachewrite` 禁用**：加在游戏上会清空静态着色器缓存，黑屏。

## 2. 环境

| 项目 | 本机情况 |
| --- | --- |
| 机器 / 系统 | Apple M6，macOS 27.2，显示器 1920×1080 @ 120 Hz |
| CrossOver | CrossOver Preview `20261111`（27.0.0.41303），D3DMetal 4.0b3 |
| Bottle | `/Volumes/LexarSSD/Bottles/WINE11`，模板 `win11_64`，区域 zh-TW |
| 游戏 | `drive_c/WINSteam/steamapps/common/The Witcher 3`，Steam app 292030，build `26238013`，5.01c（`5.0.0.1090142`） |
| 编辑器 | `drive_c/WINSteam/steamapps/common/The Witcher 3 REDkit`，Steam app 2684660，构建 `5.0.1090143`，只有 D3D12 后端 |
| 设置文件 | `drive_c/users/crossover/Documents/The Witcher 3/`：游戏 `dx12user.settings`，编辑器 `editoruser.settings` |

`cxbottle.conf` 的 `[EnvironmentVariables]`：

```text
CX_GRAPHICS_BACKEND=d3dmetal   D3DM_MTL4=1            D3DM_ENABLE_METALFX=1   D3DM_SUPPORT_DXR=1
D3DM_MAX_FPS=120               WINEMSYNC=1            MTL_HUD_ENABLED=1       DXMT_ENABLE_NVEXT=1
ROSETTA_ADVERTISE_AVX=1        D3DM_VENDOR_ID=4318    D3DM_DEVICE_ID=11525    D3DM_DEVICE_DESCRIPTION="NVIDIA GeForce RTX 5060"
```

- 显卡伪装成 NVIDIA，所以 DLSS 和光追选项都会出现（日志里 `RaytracingTier: 11`）。
- `D3DM_MAX_FPS` 是 D3DMetal 4 未公开的设置，连生成的帧一起计数。不要限到 60：真实帧率只剩约 30。

## 3. 现在生效的改动

| 改动 | 位置 | 内容 |
| --- | --- | --- |
| stream-output 代理（游戏） | `The Witcher 3\bin\x64_dx12\amd_fidelityfx_loader_dx12.dll` | MacGameFix `w3-streamout-fix` 第一版，68,608 字节，SHA-256 `45b59faa…27ed`；原版库改名为同目录 `_real.dll`（`e2d85aa0…08aa`） |
| stream-output 代理（编辑器） | `The Witcher 3 REDkit\bin\x64_RedKit\` | 同上两个文件 |
| 游戏补丁 | `witcher3.exe` 文件偏移 `0x1B7C9E0`（帧生成）、`0x228E13F`（Reflex） | `74`→`EB`、`7F 06`→`90 90`；SHA-256 `05948d72…bae0` → `c28d70704f8e06fad081fe7e9fa76dfe252e27649202eed14460bd2fff259a07` |
| 编辑器补丁 | `editor.exe` 文件偏移 `0x3D3150D`、`0x2C6096`、`0x2C60C5`、`0x28D296F` | `74`→`EB`、`01`→`00`、`01`→`00`、`7F 06`→`90 90`；SHA-256 `37a8b254…6949` → `defc57c38609678c8ee41bcffafa5367cac5a6c102941bfb8dd40613ce0544e7` |
| 补丁版 comctl32 | `drive_c/windows/winsxs/amd64_microsoft.windows.common-controls_6595b64144ccf1df_6.0.2600.2982_none_deadbeef/comctl32.dll` | Wine 11.21 `comctl32_v6` 加 SysLink 修复，SHA-256 `e4e47f8ba15485b741b04b4fb63d112f48ef37701e377e7bbc1a8428c35d6aad` |
| comctl32 加载方式 | 注册表 | `HKCU\Software\Wine\DllOverrides`：`comctl32=native,builtin`；`HKCU\Software\Wine\AppDefaults\editor.exe\DllOverrides`：`comctl32=native` |
| Steam 启动选项 | `WINSteam\userdata\837515599\config\localconfig.vdf` | 游戏 `--launcher-skip -dx12 -disablert -noaftermath -nodred -pso -trackpso`；编辑器 `-disablert -noaftermath -nodred -pso -trackpso` |
| 帧率上限 | `cxbottle.conf` | `D3DM_MAX_FPS=120` |
| 设置同步 | `~/Library/LaunchAgents/com.bowes.redkit-settings-sync.plist` | 编辑器画面设置自动跟随游戏，见 6.5 |

怀疑补丁被 Steam 还原时，对一下上面两个 exe 的 SHA-256 就知道。

## 4. 重装或 Steam 校验之后

Steam 更新、校验文件、重装都会还原两个 exe 和代理 DLL。补丁偏移只对当前构建有效。

1. 放回代理：把原版 `amd_fidelityfx_loader_dx12.dll` 改名为 `amd_fidelityfx_loader_dx12_real.dll`，放入 MacGameFix 的代理 DLL。游戏和编辑器各做一次。直接装 MacGameFix 最新版即可。
2. 游戏：确认 `witcher3.exe` 的 `0x1B7C9E0` 是 `74 17`，改成 `EB 17`。

   ```sh
   cd "/Volumes/LexarSSD/Bottles/WINE11/drive_c/WINSteam/steamapps/common/The Witcher 3/bin/x64_dx12"
   xxd -s 0x1B7C9E0 -l 2 witcher3.exe    # 必须是 74 17
   printf '\353' | dd of=witcher3.exe bs=1 seek=$((0x1B7C9E0)) conv=notrunc
   ```

   再把 `0x228E13F` 的 `7F 06` 改成 `90 90`（Reflex，见 5.3）：

   ```sh
   xxd -s 0x228E133 -l 14 witcher3.exe   # 必须是 83 3d … 00 b8 01 00 00 00 7f 06
   printf '\220\220' | dd of=witcher3.exe bs=1 seek=$((0x228E13F)) conv=notrunc
   ```

   版本变了就按特征码重新找，全文件应各只有一处：帧生成 `c6 41 1a 00 48 8b d9 80 3d ?? ?? ?? ?? 00 74`，Reflex `83 3d ?? ?? ?? ?? 00 b8 01 00 00 00 7f 06 8b 05`。
3. 编辑器：关闭编辑器后运行

   ```sh
   /Volumes/LexarSSD/Bottles/wined3dmetal/redkit-editor-patch/patch_editor.py apply
   ```

   脚本按字节特征定位，找不到或不唯一就报错不写。`status` 只读查看，`revert` 改回原版。

comctl32 修复、注册表、同步脚本、Steam 启动选项、`D3DM_MAX_FPS` 都在 bottle 或系统里，不受游戏重装影响。重建 bottle 才需要重做，文件在 `redkit-syslink-fix/`。

## 5. 游戏

### 5.1 黑屏：stream-output 代理

- 黑屏原因是游戏创建的一条 stream-output 管线，D3DMetal 处理不了。代理在 `d3d12.dll` 加载时接管 `CreateGraphicsPipelineState` 和 `CreatePipelineState`，拒绝这条管线（每次启动正好 1 条、3 个 SO 条目）。
- 代理同时对 NVIDIA Streamline 的那一处检查隐藏 Wine，游戏菜单里才有 DLSS。
- 日志 `drive_c/w3-streamout-fix.log`，游戏和编辑器共用，每次启动覆盖，没有时间戳。正常时有：

  ```text
  w3-streamout-fix loaded
  wine_get_version hidden from the Streamline check
  refused stream-output pipeline 1 (graphics desc, 3 entries)
  ```

- 装的是第一版（MacGameVideoFix `8d1f7f9`）。它和最新版只差 Streamline 检查的寄存器匹配：第一版只认 r14，5.01c 这里正好是 r14，所以能用。以后游戏更新若换了寄存器，它会悄悄失效，DLSS 变回“不支持”，换 MacGameFix 最新版即可。
- **不要用 witcher3-crossover-fix**：它不处理 Streamline，没有 DLSS。也不要在现状上运行它的 `install.command`，会造成两层代理串联。

### 5.2 帧生成：1 字节补丁

- 游戏把“检测到 Wine”存成一个标志，帧生成功能检查读到它就报“不支持”。这是读内存，代理拦不到，只能改 exe：把 `je` 改成 `jmp`。
- **不要把 Wine 整个藏起来**（改字符串、`HIDE_WINE_EXPORTS=1` 之类）：标志被清掉后游戏会在启动时构建光追管线，D3DMetal 在这里崩溃，退出时卡在约 1,650% CPU。只改这一个字节不碰标志。
- 游戏里打开帧生成对应 `dx12user.settings` 的 `DLSSGMode=1`。当前还有 `AAMode=6`（DLSS）、`DLSSQuality=1`、`EnableRT=false`、`LimitFPS=144`。
- 新游戏用 Streamline 接管 DLSS 和帧生成，这条路在 D3DMetal 4.0b3 上走得通：Streamline 最终还是调用 NGX，D3DMetal 在那一层转给 MetalFX `[INFERENCE]`。

### 5.3 Reflex 保持 On + Boost

- 引擎决定实际 Reflex 模式的函数是：不支持 Reflex 返回 0；**帧生成开着（`DLSSGMode > 0`）就返回 1**；否则返回 `[Viewport] ReflexMode`。所以开帧生成时设置里的 2（On + Boost）被强制降成 1（On）。
- 补丁把其中的 `jg`（`7F 06`）改成 `90 90`，开帧生成时也返回设置里的值。游戏和编辑器同一套代码，各打一处。
- 设置菜单的锁定和显示“开”是脚本 `game/gui/main_menu/ingamemenu/igmOptions.ws`（`Virtual_Reflex && isDLSSGEnabled` 时显示 `1` 并灰掉）和配置表里的 `disableIfDLSSGAndSet1` 标签。它们只管菜单显示，不改设置值，所以菜单里仍会显示“开”并灰着，实际用的是设置文件里的值。
- 当前 `dx12user.settings`、`editoruser.settings` 的 `[Viewport] ReflexMode` 都是 `2`。
- 注意：设置成 0 时补丁后会变成“开帧生成但 Reflex 关”，NVIDIA 要求帧生成配 Reflex，不要设 0。
- 没有在运行中验证实际模式。

## 6. 编辑器

### 6.1 启动卡死：Wine 的 SysLink 死循环

- 症状：卡在启动界面（显示 “initializing RTTI”），一个核心 100%。主线程停在 `CreateWindowExW` → comctl32 → `GetTextExtentExPointW`。
- 卡住的控件：`SysLink`，文字 `<A HREF="https://cdprojektred.atlassian.net/">Getting started</A>`，尺寸 1×1。
- 根因：`SYSLINK_Render` 在一行开头放不下一个字符时，靠 `SYSLINK_WrapLine` 强制取 1 个字符；但遇到空格时这个分支被跳过，返回 `LineLen = 0`，于是换行后又面对同一个空格，无限循环。上游修复 `1e3979fd3`（Wine-Bug 59944）让这种情况必然触发，Wine 11.21 仍有此 bug。
- 修复：Wine 11.21 的 `dlls/comctl32_v6/syslink.c`，`LineLen == 0` 分支改为

  ```c
  if(LineLen == 0)
  {
      if(x != SL_LEFTMARGIN)
      {
          /* move one line down, the word didn't fit into the line */
          x = SL_LEFTMARGIN;
          y += LineHeight;
          continue;
      }
      /* nothing fits even at the start of a line, e.g. a break
       * character in a control narrower than one character */
      LineLen = 1;
  }
  ```

- 构建：`wine-mirror/wine` 标签 `wine-11.21`，Homebrew `mingw-w64`（GCC 16.2.0）和 `bison`，`./configure --enable-archs=x86_64 --without-x …`，`make dlls/comctl32_v6/all`，strip，再把文件偏移 `0x40` 的 “Wine builtin DLL” 标记（16 字节）清零。
- 文件都在 `redkit-syslink-fix/`：源码补丁、补丁版 DLL、主线程调用栈、SysLink 创建日志。

两个必须知道的点：

- **标记必须清零**：Wine 拒绝以 native 方式加载带 builtin 标记的 DLL。
- **全局 override 必须有**：没有 `comctl32=native,builtin` 时，Steam 等程序按 builtin 加载，Wine 不认这个无标记文件，转去用 CrossOver 库目录里的 v5 `comctl32.dll`，Steam 启动即断言退出（`failed to initialize update status ui, or create initial window`）。这个问题在 wineserver 一直没退出时不会暴露，重启机器后才出现。补丁版因此对整个 bottle 生效，用户已同意。

### 6.2 stream-output 代理

编辑器进入后也会创建同一条 stream-output 管线，所以也要放代理。日志里的 `InitRenderResources failed`、`CreateShadersFromShaderCache failed` 两条断言推测是这条管线被拒绝造成的 `[INFERENCE]`，不影响使用。

### 6.3 帧生成：`editor.exe` 的两处补丁

前两处缺一不可，分别过两道关；第三处只管 Reflex：

| 补丁 | 文件偏移 | 作用 | 没有它时 |
| --- | --- | --- | --- |
| DLSS-G 可用性 | `0x3D3150D`：`74`→`EB` | 和游戏同一处检查，让引擎认定 DLSS-G 可用 | 日志是 `Streamline is supported but no DLSS-G is available` |
| Reflex 模式 | `0x28D296F`：`7F 06`→`90 90` | 同 5.3 | 开帧生成时 Reflex 被强制为 1 |
| `DLSSGUseHudless` 初值 | `0x2C6096`、`0x2C60C5`：`01`→`00` | 去掉 hudless 条件 | 引擎每帧把帧生成模式改成“关”再提交给 Streamline |

引擎每帧决定帧生成开关的条件（函数块 RVA `0x3d2f8b5`–`0x3d30a53`），全部满足才提交“开”：

| 条件 | 编辑器里的情况 |
| --- | --- |
| DLSS-G 可用且已加载 | 第一处补丁解决 |
| 渲染的是世界帧（帧信息 `+0xc5c`，只在 `CWorld::GenerateFrame` 里置位） | **必须加载一个世界**，空视口不满足 |
| 游戏未暂停（帧信息 `+0xc5d`）、窗口激活（Streamline 对象 `+0x11d`） | 满足 |
| `[PostProcess] DLSSGMode` 非 0 | 从游戏同步而来，满足 |
| `slDLSSGGetState` 的 status 为 0 | 满足 |
| `DLSSGUseHudless` 为 true 时，还要有尺寸与视口一致的 hudless 纹理 | 编辑器视口不满足，第二处补丁把它关掉 |

- `DLSSGUseHudless` 不能用设置文件改：它注册时的标志是 2，这类变量不从用户设置读取 `[INFERENCE]`。写进 `editoruser.settings` 实测无效。
- `LimitFPS` 不挡帧生成：它只被换算成帧间隔交给 Reflex。`VSync` 不在这段逻辑里。
- 关掉 hudless 后，操纵轴、选中框、调试文字在镜头移动时没有拖影（用户实测）。
- **不要在编辑器运行中切换帧生成**：运行中把 `DLSSGUseHudless` 改成关，渲染当场卡死，改回去也不恢复。从启动就关则正常。
- DLSS 超分不需要任何补丁，加载世界后就有（1280×720 → 1920×1080）。

### 6.4 打开世界

- `File` → `Open world`，或在 Asset Browser 里双击类型为 `Game World` 的那一项。
- 世界文件是 `.w2w`，每个关卡一个，在关卡目录最上层。`.w2l` 是图层，不能当世界打开。
- 本机有：`r4data\levels\` 下的 `wyzima_castle`（最小）、`island_of_mist`、`prolog_village`、`prolog_village_winter`、`kaer_morhen`、`skellige`、`the_spiral`、`novigrad`（最大），以及 `dlc\bob\data\levels\bob\bob.w2w`、`engine\reference_level\world\reference_level.w2w`。

### 6.5 画面设置跟随游戏

编辑器的画面设置在 `editoruser.settings`，由脚本自动从游戏的 `dx12user.settings` 同步，游戏优先。

| 项目 | 内容 |
| --- | --- |
| 脚本 | `redkit-settings-sync/sync_settings.py`，`--dry-run` 只看差异 |
| 触发 | launchd 监视 `Documents\The Witcher 3` 目录，登录时也运行一次 |
| 日志 | `~/Library/Logs/redkit-settings-sync.log` |
| 同步的段 | `[Rendering]`、`[Rendering/*]`、`[PostProcess]`、`[LevelOfDetail]`、`[Budget]`、`[Streaming/Textures]`、`[Foliage]`，整段按游戏重写 |
| 例外 | `[Rendering] ShouldDetectEditorGraphicsPreset` 保留编辑器的值 |
| 不同步 | `[Engine] LimitFPS`（编辑器固定 60）、`[Viewport]` 及其余各段 |

- 编辑器运行时脚本不写文件，退出后再同步。
- 在编辑器设置菜单里改的画质会被游戏的值盖掉，要改画质请在游戏里改。
- 停用：`launchctl bootout gui/501/com.bowes.redkit-settings-sync`，再删掉 plist。

## 7. Steam 启动选项

| 程序 | 启动选项 |
| --- | --- |
| 游戏 | `--launcher-skip -dx12 -disablert -noaftermath -nodred -pso -trackpso` |
| 编辑器 | `-disablert -noaftermath -nodred -pso -trackpso` |

- **禁用 `-forceshadercachewrite`**：它让静态着色器缓存可写并在启动时重建；零售版没有着色器源文件，重建不出来。加在游戏上，`content\content0\staticshaderDx12_0.cache` 从 10MB 变成 28 字节，黑屏有声音。
- **不要手动加 `-forceshadercacheusage`**：游戏的 exe 里没有这个开关；编辑器由 Steam 启动时自动带上。
- `-pso`、`-trackpso` 是做模组用的，运行时有没有作用没有验证。`-noaftermath`、`-nodred` 没有让日志里的 Aftermath / DRED 报错消失，这两项在 D3DMetal 下本来就初始化失败，不影响渲染。
- `localconfig.vdf` 只能在 Steam 没运行时改，否则会被 Steam 覆盖。

## 8. 怎么判断 DLSS 和帧生成有没有在工作

```sh
/Volumes/LexarSSD/Bottles/wined3dmetal/mfx-check.sh            # 游戏和编辑器都查
/Volumes/LexarSSD/Bottles/wined3dmetal/mfx-check.sh editor     # 只查编辑器
```

脚本用系统自带的 `heap` 列出进程里存活的 MetalFX / D3DMetal 对象，约 10 秒，不需要调试器：

| 对象 | 含义 |
| --- | --- |
| `_M4FXTemporalScalingEffectV4`、`MDETemporalScaler` | DLSS 超分在工作 |
| `_M4FXFrameInterpolatorEffect`、`MDEFrameInterpolator`、`ngx::FrameGeneratorMPL` | 帧生成在工作 |

- 只有 `MDEFrameInterpolator` 而没有 `_M4FXFrameInterpolatorEffect`，是 6.3 那种卡死状态。
- Metal HUD（`MTL_HUD_ENABLED=1`）在加载世界后会多出 `MetalFX` 段，显示输入和输出分辨率；空视口没有这一段。
- 不能用“120 帧”判断：空视口在 `LimitFPS=60` 下也是 120 帧。
- 截图对照：`redkit-dlssg-probe/hud-world-loaded-20261115-1802.png`（只有超分）、`hud-framegen-on-20261115.png`（超分加帧生成）。

## 8.1 自定义全屏分辨率：3440×1440（21:9）（2026-11-16，整个 bottle）

显示器是 4K（VG28UQL1A，3840×2160，macOS 用 HiDPI 显示为 1920×1080）。Wine 原有模式列表最高 3840×2160，有 1920×2160，没有 2160×1920。

做法：

| 改动 | 内容 |
| --- | --- |
| 注册表 `HKCU\Software\Wine\X11 Driver` | `EmulateModeset=y`（Mac 驱动也读这个键）：游戏切分辨率时不改显示器模式，由 Wine 渲染后缩放 |
| CrossOver `lib/wine/x86_64-unix/win32u.so` 文件偏移 `0x15D1C8` | 模拟分辨率表（`0x15D110`，24 档）最后一档 1280×768 改成 2160×1920；随后 `codesign -f -s -` ad-hoc 重签名（Wine 加载程序有 `disable-library-validation`）。SHA-256 前缀 `de468fe6` |

- 模拟模式的筛选规则（`win32u.so` 函数 `0x11A480`）：档位宽 ≤ 屏幕长边、高 ≤ 屏幕短边才列出。2160×1920 在 3840×2160 屏幕上能通过。
- 模式列表在 Wine 会话启动时生成，改完要让 Wine 完全退出（wineserver 结束）后才生效。
- 修改时《巫师 3》正在运行，所以先在副本上打补丁、签名，再用改名整体替换，正在运行的进程继续使用旧文件。
- CrossOver 更新或重装会还原 `win32u.so`，要重打。
- 列出模式的工具：`redkit-dlssg-probe/modes.c`（输出 `C:\modes_out.txt`）。
- 验证（用户重启 Wine 后）：模式列表里出现 `2160x1920`（两个刷新率）。列表同时变成模拟模式表的内容（多了 1920×1200、2560×1600、3840×1600、1080×960 等，原有的 1920×2160 不再出现）。
- 副作用：Wine 报告的当前桌面分辨率从 `1920x1080` 变成 `3840x2160`。游戏若选“原生 / 桌面分辨率”会按 4K 渲染，帧率可能明显下降，需要在游戏里显式选 1920×1080。
- 用户反馈：《巫师 3》用 2160×1920 异常，只有《赛博朋克 2077》能用。随后把这一档改成 **3440×1440**（21:9），同样副本加改名替换并 ad-hoc 重签名，SHA-256 前缀 `8b3675a6`。需要 Wine 完全重启后生效，尚未验证。

## 8.2 21:9电影级体验工具（2026-11-16）

自制工具 `virtual-display/`（说明和实现要点见其中 `README.md`）：用 `CGVirtualDisplay` 建虚拟屏幕并让 4K 显示器镜像它，LaunchAgent `com.bowes.cinema-21x9` 登录常驻。

- 最终配置：实际像素 **3840×1440** @ 120 Hz，HiDPI 看起来像 **1920×720**。宽度与显示器一致，像素一一对应、不缩放，上下各 360 像素黑边；字的大小与原来 4K“看起来像 1920×1080”时相同。
- 演变：先做 3440×1440（无 HiDPI，字太小），用户要求加 HiDPI，随后改用更适配显示器的 3840×1440。
- 用户确认效果很好。曾加入 HiDPI 看起来像 **2560×1080**（像素 5120×2160），但超出了后续明确要求的背屏预算。**2026-11-17 已移除此超预算档，改为普通 2560×1080**，默认仍为 HiDPI 1920×720／实际 3840×1440。
- 用户实测：玩《巫师 3》时用桌面 2560×1080 档、游戏 `Resolution="2560x1080"`，比更高分辨率省性能、画质没有损失。把桌面切回 1920×720 档会立刻覆盖游戏的 2560×1080，“桌面 1920×720 + 游戏 2560×1080”的组合不可行，原因未查。玩《巫师 3》时桌面保持 2560×1080 档。
- 已常驻运行，`system_profiler` 显示主屏幕“21:9电影级体验工具”：Resolution 3840×1440，UI Looks like 1920×720 @ 120 Hz，显示器为硬件镜像。
- 与 8.1 的关系：Wine 重启后，若 CrossOver“高分辨率模式”开启，Wine 按像素报告 3840×1440，模拟模式表里宽 ≤ 3840、高 ≤ 1440 的档位会列出（包括 3440×1440）；高分辨率模式关闭时 Wine 只看到 1920×720。CrossOver 界面里“高分辨率模式”开关显示为关，而 `user.reg` 的 `RetinaMode="y"`，两者不一致，以 Wine 重启后的实测为准。

2026-11-17 工具更新并已部署：

- 固定虚拟屏 `maxPixelsWide=3840`／`maxPixelsHigh=1440`，不再为额外逻辑尺寸扩大到 5120×2160。
- 无镜像探测实测默认 HiDPI → 普通 2560×1080 → 默认均成功；部署后的虚拟主屏模式清单也确认无超预算背屏。
- 当前 `system_profiler` 确认为默认 3840×1440／看起来 1920×720 @120 Hz，VG28UQL1A 硬件镜像，原登录 LaunchAgent 已恢复 running。
- 加入镜像前模式预算检查、精确倍率选择和物理显示器识别，避免默认切换失败后仍建立镜像。
- 上文“一一对应、不缩放、上下 360 像素黑边”依赖显示器等比居中行为；本轮只验证模式及硬件镜像，未逐像素核验面板缩放。3840×1440 比例为 8:3，并非严格 21:9。
- 未重启 Wine，未修改 Wine 补丁或游戏配置。系统设置里普通档的实际镜像切换和游戏侧分辨率仍需另行验证；工具说明与证据见 `virtual-display/README.md`。

## 8.3 屏蔽 Wine 的“显示器已变化”通知（2026-11-16，整个 bottle，待验证）

目的：游戏运行中切换 21:9电影级体验工具的桌面档位时，游戏的分辨率不被覆盖（例如桌面 1920×720 档、游戏 2560×1080）。原因推测：切档触发 macOS 显示配置变化 → Wine Mac 驱动刷新显示信息并广播显示变化 → 模拟的全屏模式被重建，游戏按新的当前模式重设分辨率 `[INFERENCE]`。

| 改动 | 内容 |
| --- | --- |
| CrossOver `lib/wine/x86_64-unix/winemac.so` 文件偏移 `0x7380` | `-[WineApplicationController sendDisplaysChanged:]` 第一字节 `55`（`push rbp`）→ `C3`（`ret`），直接返回；随后 ad-hoc 重签名，副本加改名替换。SHA-256 前缀 `dc289d7c` |

- 这个方法把 `DISPLAYS_CHANGED` 事件投递给所有 Wine 进程，macOS 显示配置回调（`cgDisplay:wasReconfiguredWithFlags:`，`0xC080`）和“程序激活时补发显示变化”都走它，两种情况一起被屏蔽。
- 风险：Wine 重启前一直沿用旧的屏幕信息。切档后窗口大小、位置、鼠标坐标可能和实际屏幕不符；对 bottle 里所有程序生效。
- 撤销：把该字节改回 `55` 并重签名，或重装 CrossOver。CrossOver 更新会还原。
- 方法实现地址的查法：`otool -ov` 列出相对方法表，按 `name` 里的选择子引用读出方法名，对应 `imp` 地址。

## 8.4 `CX_ACTIVE_GRAPHICS_BACKEND` 与帧生成的“硬件加速 GPU 计划”检查（2026-11-16，反汇编确认）

- Windows 上 DLSS 帧生成要求开启硬件加速 GPU 计划（HAGS）。Streamline 用 `D3DKMTQueryAdapterInfo` 查询 `KMTQAITYPE_WDDM_2_7_CAPS`（类型值 70 = `0x46`）。
- CrossOver 的 `win32u.so` 中 `NtGdiDdDDIQueryAdapterInfo`（`0xD660`）对类型 70 的处理：`getenv("CX_ACTIVE_GRAPHICS_BACKEND")` 等于 `"d3dmetal"` 时，把返回的标志位或上 `7`（硬件调度：受支持、已开启、默认开启），返回成功；否则返回 `STATUS_NOT_IMPLEMENTED`（`0xC0000002`），Streamline 判定帧生成不可用。只认 `d3dmetal`，`dxmt` 不算。
- 同函数顺带：类型 13 回答 `0xC1C`，类型 11 回答 0。
- `cxcompatdb.so`（CrossOver 的兼容性数据库）认识后端名 `auto`、`wined3d`、`dxmt`、`dxvk`、`d3dmetal`，读 `CX_ACTIVE_GRAPHICS_BACKEND`，并带一个 `redirect_nvngx_to_d3dmetal` 补丁：把程序加载的 `nvngx.dll` 重定向到 `lib/apple_gptk/wine/x86_64-windows/nvngx.dll`（D3DMetal 的版本，日志文字 `HACK: redirecting nvngx.dll to D3DMetal original`）。
- 与 `cxbottle.conf` 里 `CX_GRAPHICS_BACKEND="d3dmetal"` 的关系：后者是 bottle 设置（可为 `auto`），前者是 CrossOver 为当前进程实际选定的后端 `[INFERENCE]`，由谁在何时设置没有查。

## 9. 踩过的坑

- 验证改动要做冷启动（wineserver 完全退出后再启动）。comctl32 的问题就是因为只在没重启过的会话里测，重启机器后才暴露。
- 杀进程前核对 pid 和启动时间。曾把用户刚重启的编辑器当成卡死的旧进程杀掉。
- `pgrep … | cut` 的退出码是 `cut` 的，判断进程是否存在要直接用 `pgrep` 的退出码。
- `winedbg` 查看内存的写法是 `x /8b 表达式`。断点不命中时脚本会卡在 `cont`，不要强杀 winedbg（可能连带结束被调试进程），用 `DebugBreakProcess` 让它停下继续执行 `detach`（`redkit-dlssg-probe/brk.c`）。
- 只读探测优先：`redkit-dlssg-probe/peek.c` 用 `ReadProcessMemory` 读设置变量和 Streamline 对象，不暂停进程。Streamline 对象指针在 `0x14bf70ba0`，`+0x111` 为 1 表示上一帧被判为关闭帧生成。这些地址只对当前构建有效。
- 光追：`D3DM_SUPPORT_DXR=1` 开着，游戏和编辑器的菜单里光追都可选，不要开。

## 10. 已上报和待办

- MacGameFix#26：已回帖报告 5.01c 的补丁位置和实测结果。
- CrossOver Preview 报告 #4794（REDkit 启动卡死）：已提交。正文在 `<` 处被截断，其余在后续评论里；附件没有传上去，需要手动从 `redkit-syslink-fix/` 上传。报告里 REDkit 的 Steam app ID 写错了，应为 2684660，尚未更正。
- 上游 Wine：SysLink 修复还没提交。WineHQ bugzilla 有反爬校验，要手动操作；源码需要重新获取后才能出 `git format-patch`。
- 没有记录的：帧数、长时间稳定性、快速旅行和退出是否正常。

## 11. `wined3dmetal/` 里留下的东西

| 路径 | 用途 |
| --- | --- |
| `witcher3-crossover-dlssg-notes-20261115.md` | 本文 |
| `redkit-editor-patch/` | `patch_editor.py` 和说明 |
| `redkit-syslink-fix/` | SysLink 源码补丁、补丁版 DLL、调用栈和日志摘录 |
| `redkit-settings-sync/` | 同步脚本和 launchd plist 副本 |
| `redkit-dlssg-probe/` | 探测程序源码、输出和两张 HUD 截图 |
| `mfx-check.sh` | 第 8 节的判定脚本 |

备份、着色器缓存副本、临时文件、崩溃转储已全部删除。游戏和编辑器目录里的 `amd_fidelityfx_loader_dx12_real.dll` 不是备份，是代理要转发到的原版库，不能删。

## 12. 参考

- MathiasKowoll/MacGameFix：<https://github.com/MathiasKowoll/MacGameFix>（`fixes/w3-streamout-fix.c`），issue #26：<https://github.com/MathiasKowoll/MacGameFix/issues/26>
- lypiut/macOs-crossover-game-patch：<https://github.com/lypiut/macOs-crossover-game-patch>（只支持 5.01，build 25773555）
- gabrielmaialva33 的 gist（各 build 的补丁偏移表，含 5.01c）：<https://gist.github.com/gabrielmaialva33/33ebb2542f0513d55100b22aa2149ff5>
- tholtman1-del/witcher3-crossover-fix：<https://github.com/tholtman1-del/witcher3-crossover-fix>（黑屏原因的最初发现者）
- frankea/Whisky#231：<https://github.com/frankea/Whisky/pull/231>（另一款游戏开帧生成导致 WindowServer 卡死的报告）

## 14. 清理 REDkit 工作区与运行生成文件（2026-11-16）

用户确认不需要 REDkit 工作数据，按“不留备份、坏了重装”的原则清理。

- `C:\REDkit\Depot`（66GB）已删除。它是 REDkit 首次启动生成的 uncook 资源副本，不是编辑器安装文件；目录里有 `Depot/depot_info.json`。和 Steam 安装目录 `r4data` 无硬链接。`C:\REDkit\Projects`（4.5MB 用户工程）保留。
- `The Witcher 3 REDkit` 安装目录由约 103GB 减至 102GB，只清掉可重建项：`bin/editor.log`（21MB）、`bin/scriptstudio.log`、`bin/uncook …log`（19MB）、`r4data` 三个 shader cache（约 765MB）和 `r4data/dep.cache`（14MB）。启动编辑器会重新生成缓存。
- Steam manifest `appmanifest_2684660.acf` 记录安装大小 110,011,047,004 字节（约 102GB）。现存最大内容：`assets/w3_audio` 28GB、`r4data/levels` 22GB、`r4data/dlc` 16GB、`environment` 7.8GB、`thumbnails` 7.5GB、`movies` 6.9GB、`animations` 5.3GB。这些在安装目录结构中，是编辑器使用的游戏资源，不是本次启动产生的临时缓存；没有删。
- REDkit 目录本身没有额外膨胀到 100GB：从首次测量起就是约 103GB，与 Steam manifest 的约 110GB（十进制）相符。额外占用的 66GB 在 `C:\REDkit\Depot`，与安装目录分开。
