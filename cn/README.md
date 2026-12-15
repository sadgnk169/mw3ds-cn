# MW3DS 中文汉化分叉

基于 [mw3ds](https://github.com/3ds-conspiracy/mw3ds) 0.3.1（`fd000914`）的中文引擎与转换器补丁，外加一份中文界面词表。**这个仓库只有代码和一张词表**：没有 Morrowind 游戏数据，没有汉化补丁本体，也没有任何编译成品。

An unofficial Chinese-localization fork of mw3ds 0.3.1 (`fd000914`). Code patch and one interface word table only — no game data, no translation patch files, no builds.

## 补丁内容

59 个文件，全部是上游 0.3.1 里已有文件的修改，没有新增源文件。

| 范围 | 文件 | 做了什么 |
|---|---|---|
| 字库与断行 | `tools/convert/uiassets.py`、`source/mwgui/widgets.cpp`、`widgets.hpp`、`uitheme.hpp` | 用 `MW3DS_CJK_FONT` 指定的 TrueType 字体生成第二张字库页；中英混排的断行、标点悬挂、全角括号不落行尾 |
| 界面文案 | `source/mwgui/` 下 29 个文件（含 2 个头文件）：`windowmanagerimp.cpp`、`class.cpp`、`race.cpp`、`hud.cpp`、`statswindow.cpp`、`inventorywindow.cpp`、`container.cpp`、`journalwindow.cpp`、`mainmenu.cpp`、`mapwindow.cpp`、`bookwindow.cpp`、`savegamedialog.cpp/.hpp`、`settingswindow.cpp`、`quickkeysmenu.cpp`、`tooltips.cpp`、`waitdialog.cpp`、`jailscreen.cpp`、`tradewindow.cpp`、`travelwindow.cpp`、`trainingwindow.cpp`、`repair.cpp`、`spellwindow.cpp`、`spellbuyingwindow.cpp`、`spellcreationdialog.cpp`、`enchantingdialog.cpp`、`loadingscreen.cpp/.hpp`、`inventoryhelpers.hpp` | 把写死在代码里的英文送去查词表；少数引擎自有的提示语（存档地名、交互提示、`effectLabel`）单独处理；书页按钮改文字按钮（原贴图把英文烤在图里） |
| 对话与话题 | `source/mwdialogue/dialoguemanagerimp.cpp`、`keywordsearch.cpp`、`source/mwgui/dialogue.cpp` | 中文话题的匹配与学取、长句换行不吞段、`{话题,话题}` 提示组 |
| 数值与提示 | `source/mwclass/` 5 个、`source/mwmechanics/` 5 个、`source/mwworld/` 5 个、`source/mwstate/statemanagerimp.cpp` | 药水名、装备与技能附注、门与容器交互提示等走词表 |
| 稳定性 | `source/engine.cpp`、`source/components/debug/debuglog.cpp/.hpp` | 合盖休眠：只有在没有帧、没有加载在飞时才允许 `aptSetSleepAllowed`，唤醒后重起帧钟；加载界面重入导致的崩溃已修 |
| 转换器 | `tools/convert/mwfiles.py`、`level.py`、`build_game.py`、`uiassets.py`、`movies.py` | 词表覆盖层（`MW3DS_strings.txt` / `_levelup.txt` / `_quiz.txt`）、插件代码页、CJK 字库页与 `MW3DS_CJK_AA` |

两项稳定性修复在真机上验证过：合盖不再卡死，加载界面不再崩溃。

## 不包含什么

- Morrowind 游戏数据：没有任何 `.esm`、`.bsa`、`.esp`。
- 转换产物与成品：没有 `out/`、`build/`、`*.elf`、`*.3dsx`、`*.smdh`、`*.cia`。
- 模组内容：Morrowind Optimization Patch 与 Project Atlas 仍按上游做法走 submodule，本仓库不带它们的文件。
- 升级文案与职业问答的译文（`MW3DS_levelup.txt`、`MW3DS_quiz.txt`）：这两张表是对 `Morrowind.ini` 里 `[Level Up]` 与 `[Question N]` 原文的译文覆盖层，属于游戏文本的翻译，不在本仓库分发。没有它们也能正常构建，游戏会显示 ini 里的英文；想补的话格式见 [`cn/data/README.md`](data/README.md)。

## 汉化补丁怎么拿

补丁本体请自取：[Nexus Mods 53885](https://www.nexusmods.com/morrowind/mods/53885?tab=files) → 下载 **TE3 Pack Rat en-cn**。

构建中文包时验证过的版本是 v2026.08.04，校验值如下，可用于确认下载到的是同一份：

| 文件 | 大小 | SHA256 |
|---|---|---|
| `TE3 Pack Rat en-cn 53885 v2026.08.04 … .zip` | 5,117,440 字节 | `C3EFCC45361B0C06117A7F5C2AA009A40217B296BCD413237FE6CD59BB45E40C` |
| `tes3cn_Morrowind.esp` | 13,027,768 字节 | `7227B5C8700172CB5D1316BFFA6EF18D2E28E5BA80DFBF485A315D1737EA8942` |
| `tes3cn_Tribunal.esp` | 2,801,989 字节 | `D9D3E5346A41BE4D9F79607E5F93C8C3D7C14408831DBA8EC1A3F160944DB6A2` |

把解出来的 `.esp` 放进 Morrowind 安装目录的 `Data Files/`。

## 界面词表

[`cn/data/MW3DS_strings.txt`](data/MW3DS_strings.txt)，523 条，格式与注意事项见 [`cn/data/README.md`](data/README.md)。复制进 `Data Files/` 即可，转换时自动读取。

## 构建

先按上游 [`README.md`](../README.md) 的 Quick start 把前提装好（Morrowind、Python 3.10+、MSYS2＋devkitPro），然后：

1. `.env.example` 复制成 `.env`，填 `MW3DS_MORROWIND_DIR`（含 `Morrowind.ini` 与 `Data Files` 的那一层）与 `MW3DS_MSYS2_DIR`。
2. `python tools/build/setup.py` 装齐工具链。
3. 在 `.env` 里补上汉化要用的几项：

   ```ini
   # 汉化插件
   MW3DS_PLUGINS=tes3cn_Morrowind.esp
   MW3DS_ENCODING=win1252
   MW3DS_ENCODING_PLUGINS=gbk

   # 中文点阵字库：一个 TrueType/OpenType 字体文件
   MW3DS_CJK_FONT=C:\Windows\Fonts\simsun.ttc
   MW3DS_CJK_AA=1
   ```

   `MW3DS_CJK_AA=1` 保留抗锯齿的灰度，缺了它中文会变成硬边。

   **不要设置 `MW3DS_CJK_PITCH`，使用默认的 16**：1024×1024 的字库页在格距 16 下有 4096 格，改成 17 只剩 3600 格，而全岛含血月要用 3898 个字形，会缺字。字体字形超出字身（如 LXGW 文楷）也用 16，本项目实际构建就是这么用的。
4. `python tools/build/build_cia_mods.py --old3ds`（新 3DS 去掉 `--old3ds`）。第一次转换要一小时以上，之后改引擎可加 `--skip-convert` 复用已转换的数据。

只编引擎、不打包：

```sh
make
```

需要 `DEVKITARM` 已设好（`tools/build/setup.py` 会装好），产出 `mw3ds.elf`。仓库里没有 `gfx/`，所以不需要 `tex3ds`。

## 许可与致谢

代码沿用上游的 **GPL-3.0-or-later**（见 [`LICENSE`](../LICENSE)）。按上游 README 的说明，这个许可只覆盖代码，**不授予 Morrowind 或任何其他 Bethesda 内容的任何权利**。译文与补丁仅用于学习参考，游戏本体与汉化补丁请自备。

上游不接受 Pull request，所以这里是分叉而不是提交。感谢 [3ds-conspiracy/mw3ds](https://github.com/3ds-conspiracy/mw3ds) 的作者，以及 [TE3 Pack Rat](https://www.nexusmods.com/morrowind/mods/53885) 的译者。

## 文档

- [`docs/AGENT-HANDBOOK.md`](docs/AGENT-HANDBOOK.md) — 字体页、断行、转换流程与踩过的坑
- [`docs/核对清单.md`](docs/核对清单.md) — 仓库自检清单
- [`docs/实机测试清单.md`](docs/实机测试清单.md) — 上机后快速确认这一版没坏
- [`docs/玩家说明书.md`](docs/玩家说明书.md) — 玩法、性能与已知问题
