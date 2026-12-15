# MW3DS 中文汉化分叉 · 工程手册

这份手册讲的是**怎么让 MW3DS 显示中文**：字库怎么生成、断行按什么规则、转换流水线的参数怎么配、以及已知的坑。面向要复现构建或继续改汉化的人。

仓库结构：引擎在 `source/`，转换器在 `tools/convert/`，本分叉的补丁就是这两处共 59 个文件的修改；界面词表在 `cn/data/`；上游 0.3.1 的原始文档（`README.md`、`LANGUAGES.md`、`spec/`）随合并更新，本项目未改。

配套文档：[`核对清单.md`](核对清单.md)（仓库自检）、[`实机测试清单.md`](实机测试清单.md)（上机验证）、[`玩家说明书.md`](玩家说明书.md)（玩法与已知问题）。

## 1. 工具链

- **MSYS2** + devkitPro 的 pacman 源，`make` 与 `devkitARM` 由 `python tools/build/setup.py` 装齐（上游 README 的 Quick start 有完整步骤）。
- 需要 `arm-none-eabi-gcc`（devkitARM 版）、`libctru`、`citro2d`、`citro3d`、`3ds-zlib`。验证过的组合是 devkitARM gcc 16.1.0 / binutils 2.46 / libctru 2.7.1 / citro2d 1.7.0 / citro3d 1.7.1。
- **仓库里没有 `gfx/`**，所以不需要 `tex3ds`；字库图集是转换器在转换阶段生成的 `.t3x`，不是构建阶段的资源。
- Python 3.10+；装完 `setup.py` 后转换与打包都用同一套解释器（不要指望系统里的 `py` 或应用商店的 `python` 能直接跑，缺 numpy/Pillow）。
- 打包需要 `makerom.exe`；`setup.py` 会自动下载并在 `.env` 里填好 `MW3DS_CTR_TOOLS_DIR`。

环境变量从 `.env` 读（`tools/convert/envfile.py`），已经存在的进程环境变量优先于文件。

## 2. 构建流水线

### 2.1 通用三步

```sh
python tools/convert/level.py ...          # 1. 转换：游戏数据 + 汉化插件 + 词表 → out/<数据目录>
make                                       # 2. 编译引擎 → mw3ds.elf（需要 DEVKITARM）
python tools/build/make_cia.py --prebuilt --data <数据目录> --out build/<名字>.cia   # 3. 打包
```

打包要用上次编出来的 `mw3ds.elf` 与 `mw3ds.smdh`，两者都在仓库根；版本号来自环境变量 `MW3DS_VERSION`。日常用 `python tools/build/build_cia_mods.py [--old3ds]` 一条命令跑完上面三步，改完引擎只想重打包时加 `--skip-convert`。

### 2.2 汉化必须的三个开关

```ini
MW3DS_CJK_FONT=C:\Windows\Fonts\simsun.ttc   # 一个 TrueType/OpenType 字体文件
MW3DS_CJK_AA=1                               # 保留抗锯齿灰度；漏了中文变硬边
MW3DS_ENCODING_PLUGINS=gbk                   # 汉化 esp 的代码页；漏了读出来是乱码
```

漏掉 `MW3DS_CJK_FONT` 不会报错，只会静默退回上游的二值点阵字库——中文能显示但难看得多。

### 2.3 新 / 旧 3DS 是**两份数据**，不是两个程序

差别只在转换参数：旧 3DS 把贴图压到 `--max-tex 128` 并且少存 mip，新 3DS 用全尺寸贴图与完整 mip。同一个 `mw3ds.elf` 通吃两台机器。

四个参数**必须成组切换**：`--max-tex`、`--mips`、overlay 集合、输出目录。换数据目录等于贴图全量重编码（全岛要将近一小时）。

`game.json` 里的 `max_tex` 就是机型标记（新 256 / 旧 128），引擎启动时读它；旧 3DS 遇到大于 128 的数据会显示"装错版本"的屏并退出，而不是在第一次读取时黑屏。

### 2.4 全岛与资料片

`make_cia.py` 没有 `--world` 开关，全岛必须显式给 `--data` / `--out`。`--tribunal` 只做两件事：把 `Tribunal.esm` 排到后面，并让 `level.py` 的 `addon_interiors()` 并入它的室内格——它**本身不带 Mournhold**，室内格是按镇名前缀挑的，资料片城市靠这一步显式并入。

插件通过 `MW3DS_PLUGINS` 指定（`;` 分隔，按载入顺序）：

```ini
MW3DS_PLUGINS=tes3cn_Morrowind.esp;tes3cn_Tribunal.esp
```

### 2.5 正确的日志长什么样

转换成功时会打印形如 `converting 1230 interiors + 2156 exterior cells`、`ui: CJK font 1024x1024, pitch 16 antialiased, … 0 characters left out`、`game.json …: 3386 cells`。**`0 characters left out` 是缺字到零的判据**，出现非零就说明字库字符集漏了来源，界面上会显示 `?`。

打包时仓库里会再暂存一份数据，留足磁盘（全岛数据 1.2 GB，打包峰值约 3 GB）。

## 3. 汉化是怎么接进去的

四类文本来源，缺一类就会漏字或漏译：

1. 记录文本（NPC 名、对话、法术名、GMST 等）——由汉化 esp 提供，按 GBK 解。
2. 翻译文件 `.cel` / `.top` / `.mrk`——同样是 GBK，必须用 `PLUGIN_CODEC` 解，不能按记录代码页走。
3. 引擎自己写死在代码里的英文——由界面词表 `MW3DS_strings.txt` 覆盖。
4. 不落在任何记录里的文本——职业问答与升级文案，分别是 `MW3DS_quiz.txt` 与 `MW3DS_levelup.txt`（本仓库不分发这两张表，见 [`../README.md`](../README.md)）。

字库字符集由 `uiassets.py` 的 `cjk_charset()` 汇总上述四类再加一张固定标点表（含 `·`），生成第二张图集页 `ui/font_cjk.t3x`。**任何新出现的文本来源都要同时被 `cjk_charset()` 读到**，否则新字没有字形。

## 4. 已知的坑

1. **别在真实游戏目录上改**：`Data Files` 常是镜像或硬链接，覆盖会写穿到原始安装。要改先删再拷，改完回真实目录核对。
2. **`.cel` / `.top` / `.mrk` 是 GBK**，必须用 `PLUGIN_CODEC` 解（`level.py: translation_files()`）。
3. **电影有缓存**：换片源先删 `<数据目录>\movies\*.mwv` 与 `music\movie_*.snd`，否则还是旧画面。
4. **电影只认 6 个名字**：`bethesda logo`、`mw_intro`、`mw_end`、`mw_cavern`、`mw_logo`、`mw_credits`（血月另有 `bm_*`）。
5. **`textures.py` 的缓存写在 `<repo>/out/`**：仓库副本里必须有 `out/` 目录，否则最后一步会崩。
6. **`MW3DS_OUT` 决定缓存键**：换输出目录＝全量重编码贴图。
7. **`uiSetStrings` 必须在 `uiLoadTheme` 之后**：顺序反了，加载界面仍然显示英文（这是已知限制，不是漏译）。
8. **词表按整串匹配**（含结尾空格）：被 `uiWrap` 拆行的长句不会命中，不要为此改查表逻辑；拼接句要用 `uiShownf("… %s …", {x})`。
9. **单字标签最容易漏**：按钮与页签都走 `uiTextCentered → uiText → uiShown`，补词表即生效，因为查表在 `uiShown` 这一层。
10. **字库字符集必须包含界面词表**：词表里的字不在任何游戏记录里，漏了就显示 `?`。
11. **CJK 图集最大 1024×1024**：tex3ds 与 3DS 的 GPU 都拒绝 2048。格距 16 时有 64×64＝4096 格。**不要加宽格距**：17 只剩 3600 格，而全岛含血月要用 3898 个字形，会缺字。
12. **字库开关**：`MW3DS_CJK_AA=1` 保留灰度；`MW3DS_CJK_PITCH` 保持默认 16，不要改。字形超出字身的字体（如 LXGW 文楷）也用 16，本项目实际构建就是这么用的。
13. **自绘排版不会自动吃到 CJK 断行**：新写的逐词/逐行绘制要先看导出的 `uiBreakable` / `uiNoLineStart` / `uiNoLineEnd`，禁则表要留中点。
14. **译文的 `{话题,话题}` 是提示组**：`dialoguemanagerimp.cpp` 会学掉并从正文里删掉；正文里还能看到花括号，说明那条路径没走到。
15. **标题与读档界面的词表是常驻表**：`loadStartupTheme()` 把 `game.json` 的 `strings` 读成 `uiStartupStrings()`，与游戏内的查表是两套入口。
16. **升级文案是第四类"不在记录里的文本"**：`[Level Up]` 由 `levelup_texts()` 读，覆盖 `Morrowind.ini`；它必须同时被 `cjk_charset()` 读到，否则新字缺字形。
17. **书页正文可用 `MW3DS_books.json` 覆盖**：键是 BOOK 记录 id（不分大小写），值与记录 `TEXT` 同格式；文件存在才生效（`build_game.py: book_override()`）。本仓库不含该文件。
18. **地图标记的文字来自标签名（英文），不是单元格显示名**：已改走 `w.game.cellLabel(l.text)`；以后给地图加文字，先想清楚要拿内部名还是显示名。
19. **从备份恢复源码后要改 mtime**：`Copy-Item` 保留旧时间戳，`make` 会跳过重编，症状是产物里还是旧字符串。恢复后更新 `LastWriteTime` 再编。
20. **新 / 旧 3DS 的差别只有数据**：只换 CIA 不换数据＝机型对了、配置还是错的。
21. **别用 PowerShell 整文件重写中文文档**：`[System.IO.File]::WriteAllText` 曾把一份中文文档里的全角左括号全写成 `0`（`（` 归零而 `）` 仍是 238 个）。用编辑器或 `edit` 工具改，改完数一下 `（` 与 `）` 是否配对、表格的竖线是否还在。

## 5. 已改动的源码清单

### 转换器（`tools/convert/`）

- `mwfiles.py`：`ENCODINGS` 加 `gbk` / `gb18030`、`MW3DS_ENCODING_PLUGINS`、`codec_for()`、`Record.codec`、`text()` / `text_bytes()` 带 codec、CELL 合并保留 codec、GMST 的 `STRV` 用记录 codec。
- `build_game.py`：`info_conditions()` 与派系 `ranks` 用记录 codec；`plugin_journal_infos()` 读「附加内容 + 插件」；`book_override()`（`Data Files/MW3DS_books.json`）。
- `level.py`：`translation_files()` 用 `PLUGIN_CODEC`；`ui_strings()`（`MW3DS_strings.txt`）；`levelup_texts()`（`MW3DS_levelup.txt` 覆盖 ini 的 `[Level Up]`）；`addon_interiors()`；门闭包 `door_destination_names()`；`class_quiz()` 优先读 `MW3DS_quiz.txt`。
- `uiassets.py`：`build_cjk_font()`（第二张图集页 `ui/font_cjk.t3x`，16px / 1024×1024，灰度可开关，汉字居中）；`cjk_charset()`（记录 ＋ 翻译文件 ＋ 三张 txt ＋ 标点表）；`MW3DS_CJK_PITCH` / `MW3DS_CJK_AA`。
- `movies.py`：`SIZE=(320,240)`，画布按幂次推导。

### 引擎（`source/`）

- `mwgui/uitheme.hpp`：`UiGlyph.page`；`UiThemeDef.{cjkFile,cjkW,cjkH,cjkGlyphs}`。
- `mwworld/esmstore.{hpp,cpp}`：解析 `ui.cjk` 与根 `strings`；`uiTexts` / `uiText()` / `cellLabel()` / `gameLoadUiStrings()`。
- `mwgui/widgets.cpp`：第二张纹理 `s_cjkTex`（线性内存）、`glyphOf`、`wrapUncached()` 的 CJK 断行、`uiShown()`、`uiShownf()`、`uiSetStartupStrings()` / `uiStartupStrings()`，以及导出的 `uiBreakable` / `uiNoLineStart` / `uiNoLineEnd`。
- `mwgui/dialogue.cpp`：对话面板按 CJK 单元排版。
- `mwgui/loadingscreen.cpp`：`loadStartupTheme()` 读 `strings`。
- `mwdialogue/keywordsearch.cpp`：词边界判定加「前一字节 ≥ 0x80 也算词首」，中文话题才匹配得上。
- `mwdialogue/dialoguemanagerimp.cpp`：`braceTopics` / `braceTopicsRemoved` / `learnBraces`。
- `mwgui/class.cpp`、`quickkeysmenu.cpp`、`savegamedialog.cpp`、`mwmechanics/mechanicsmanagerimp.cpp`：拼接句改走 `uiShownf`。
- `mwgui/mapwindow.cpp`：地图标记改走 `w.game.cellLabel()`。
- `mwmechanics/alchemy.cpp`：药水名走 `uiShownf("%s Potion")`；`effectLabel()` 按中文的「属性 / 技能」判断要不要特化（英文兜底）。
- `mwgui/travelwindow.cpp`、`mwworld/actiondoor.cpp`：`" is not converted yet."` 走 `uiShownf`（后者补了 `#include "mwgui/widgets.hpp"`）。
- `engine.cpp`：`uiLoadTheme` 之后 `uiSetStrings(...)`；`delete session` 之后回落 `uiStartupStrings()`；`dataMaxTex()` 的机型检查；合盖休眠的 `sleepHoldOn()` / `sleepHoldOff()` 计数与 `aptSetSleepAllowed`。
- `components/debug/debuglog.{hpp,cpp}`：休眠诊断走独立的 `sleep.txt`，每次 `fopen` / `fclose`，不与 `logf` 共用锁。
