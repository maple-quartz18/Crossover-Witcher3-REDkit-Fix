# REDkit 编辑器补丁：在 CrossOver / D3DMetal 下启用 3D 视口帧生成

适用：The Witcher 3 REDkit `editor.exe`，构建 5.0.1090143（原版 SHA-256 `37a8b254…6949`）。
背景和分析过程见上级目录的 `witcher3-crossover-dlssg-notes-20261115.md` 6.3 节。

## 用法

先关闭编辑器，然后：

```sh
./patch_editor.py status   # 查看当前状态，只读
./patch_editor.py apply    # 打补丁（不留备份）
./patch_editor.py revert   # 改回原版字节
```

默认路径是 WINE11 bottle 里的 `editor.exe`，也可以在命令后面跟一个路径。

## 改了什么

| 名称 | 当前构建的文件偏移 | 改动 | 作用 |
| --- | --- | --- | --- |
| `dlssg-available` | `0x3D3150D` | `74` → `EB` | 引擎保持 DLSS-G 为可用 |
| `hudless-default (default)` | `0x2C6096` | `01` → `00` | `DLSSGUseHudless` 默认值改为 false |
| `hudless-default (value)` | `0x2C60C5` | `01` → `00` | `DLSSGUseHudless` 当前值改为 false |
| `reflex-mode` | `0x28D296F` | `7F 06` → `90 90` | 开帧生成时不再把 Reflex 强制成 1，按设置里的 `ReflexMode`（2 = On + Boost） |

打完后 SHA-256 为 `defc57c3…44e7`。

- 脚本按字节特征定位，不依赖固定偏移；`DLSSGUseHudless` 那一处还会核对注册时引用的变量名。特征找不到或不唯一时直接报错，不会写文件。
- 帧生成只在加载了世界的视口里生效，空视口不会开。
- Steam 更新或校验文件会还原 exe，之后重新 `apply` 即可；如果更新改动了相关代码导致特征失配，需要重新分析。
- 不要在编辑器运行中切换帧生成相关设置，实测会卡死。

## 相关但不在本脚本内的修复

- 编辑器启动卡死（SysLink）：`../redkit-syslink-fix/`，补丁版 comctl32 和 Wine 源码补丁。
- stream-output 代理 DLL：见笔记 5.1、6.2 节。
- 游戏 `witcher3.exe` 的两处补丁（帧生成 `0x1B7C9E0`、Reflex `0x228E13F`）本脚本不处理，见笔记第 4 节。
