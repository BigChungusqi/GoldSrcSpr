[English](README.md) | 简体中文

# GoldSrcSpr — SprExplorer.exe 逆向还原程序（Qt / MinGW / CMake）

**GoldSrcSpr** 是对原版 `SprExplorer.exe`（Wrench Software，2003，Delphi 7 原生 PE32）进行重新逆向分析后，
使用现代 C++17 + Qt 6 Widgets 重建的实现。逆向依据为 Ghidra 工程与报告
（516 个应用函数、10 个 DFM 窗体、RTTI 事件绑定、`.spr` / `.pak` / GIF / QC / 调色板行为）。

- 程序名：**GoldSrcSpr**，版本 **1.0**（可执行文件 `GoldSrcSpr.exe`，含 Windows 版本信息资源 `1.0.0.0`）
- 作者：**BigChungusqi、deepseek**
- 关于对话框已移除原版全部内容与网页链接，仅说明本程序为重新逆向 `SprExplorer.exe` 的还原实现（显示 `Version 1.0`）
- 新增：**多语言界面**（English / 简体中文，运行时切换）+ **多语言制作器**（可视化新建、编辑、保存、应用语言包）

## 构建环境

| 组件 | 版本 |
|---|---|
| Qt（静态） | 6.11.1（由 `qtbase` 以 `-static -static-runtime` 构建） |
| MinGW | GCC 13.1.0（MinGW-w64） |
| CMake | 3.30.5 |
| Ninja | 1.12.1 |

### 静态 Qt 6 构建（一次性，安装到 `<QtStaticPrefix>`）

```bash
mkdir -p <QtStaticBuild> && cd <QtStaticBuild>
export PATH="<MinGW>/bin:<Ninja>:<CMake>/bin:$PATH"
"<QtSrc>/qtbase/configure.bat" -prefix "<QtStaticPrefix>" \
  -static -static-runtime -release -opensource -confirm-license -nomake examples -nomake tests
ninja -j6
cmake --install .
```

### 构建 GoldSrcSpr（完全静态链接）

```bash
cmake -S . -B build_static -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="<QtStaticPrefix>" \
  -DCMAKE_MAKE_PROGRAM="<Ninja>/ninja.exe" \
  -DCMAKE_CXX_COMPILER="<MinGW>/bin/g++.exe"
cmake --build build_static -j4
```

`CMakeLists.txt` 在 MinGW 下自动追加 `-static -static-libgcc -static-libstdc++`，并在检测到静态 Qt 时通过
`qt_import_plugins()` 把 Windows 平台插件、Offscreen 平台插件和 GIF 图像插件静态导入可执行文件。
产物 `build_static/GoldSrcSpr.exe` 为 **单文件 47 MB**，仅依赖 Windows 系统 DLL（KERNEL32、USER32、GDI32、
SHELL32、ADVAPI32、OLE32、d3d11、dwmapi 等），**不依赖任何 Qt DLL、MinGW 运行库或外部插件目录**。

`dist/` 目录为独立可分发的静态版本，只包含：

```
dist/
  GoldSrcSpr.exe     # 静态链接单文件，版本 1.0
  lang/              # 外部语言包目录（可为空；内置 en / zh_CN 已编入 exe）
```

可直接运行：

```bat
dist\GoldSrcSpr.exe
dist\GoldSrcSpr.exe sample.spr
dist\GoldSrcSpr.exe some.pak
```

## 目录结构

| 路径 | 说明 |
|---|---|
| `src/main.cpp` | 入口、浅色 Fusion 主题、I18n 初始化、异常处理 |
| `src/i18n.*` | 多语言核心：内置资源 `:/lang/en.json`、`:/lang/zh_CN.json`，外部 `<exeDir>/lang/*.json` 覆盖/扩展；`T("source")` 查找当前语言，缺失回退英文 |
| `src/langmaker.*` | 多语言制作器对话框：语言选择、元数据、字符串表、搜索/仅未翻译过滤、逐条编辑、保存/另存/应用到程序 |
| `src/aboutdialog.*` | 新关于对话框：GoldSrcSpr 名称、逆向说明、作者 BigChungusqi / deepseek、技术栈；无原版内容与链接 |
| `src/mainwindow.*` | 主窗体：菜单（含 Language 菜单）、工具栏、帧瓦片列表、动画预览、信息面板、最近文件 `GoldSrcSpr.ini`、运行时界面重译 |
| `src/sprformat.*` | `IDSP` v2 `.spr` 读写与帧渲染（normal / additive / indexalpha / alphatest） |
| `src/spritecompiler.*` | 精灵编译：活动帧建 256 色调色板、alphatest 右下角透明色入索引 255、`0.3R+0.6G+0.1B` 最近色、半径、原点 `-(w/2)` |
| `src/pakarchive.*` | `PACK` 头 + 64 字节目录项读取与提取 |
| `src/gifencoder.*` | 自实现 GIF89a/LZW 编码器（单帧与 NETSCAPE2.0 循环动画） |
| `src/exporters.*` | 24bpp BMP/TGA、QC 反编译、RAW 768B / JASC-PAL 调色板导出 |
| `src/compilewizard.*` | 新建精灵向导（Welcome→Prepare→Kind→Status→**Compile**→Finished）与 QC 解析；`preloadQc()` 可预载 QC |
| `src/pakform.*` | PAK 浏览器（目录树 + 列表 + 导出/另存/打开；批量导出接入全局进度窗体） |
| `src/splashscreen.*` | 启动画面（300×200 无边框置顶、GoldSrcSpr 1.0 新绘制图、TimerSplash 1200ms 自动关闭） |
| `src/progressform.*` | 全局进度窗体 `TProgressForm`（379×120、`&Progress`/`edInfo`/`ProgressBar`/`&Cancel`，可取消批量导出） |
| `src/palettedialog.*` | 调色板查看与导出 |
| `src/previewdialog.*`、`src/previewcanvas.*` | 完整预览窗（播放/暂停） |
| `src/configdialog.*` | 配置窗体（注册/注销 `.spr` 关联、清空最近文件） |
| `src/exportbmpdialog.*` | 多 BMP 导出（目录 + `%d` 模板校验） |
| `lang/en.json`、`lang/zh_CN.json` | 内置语言包源码（经 `resources.qrc` 编译进程序） |
| `tests/core_test.cpp` | 格式/编译器/编码器/PAK 核心自测（55 项） |
| `tests/ui_smoke.cpp` | 全部窗体 GUI 冒烟测试、语言切换与多语言制作器端到端测试并输出截图 |
| `GoldSrcSpr.rc` | Windows 版本信息资源（FileVersion / ProductVersion = 1.0） |
| `shots/` | GUI 测试截图（由 `ui_smoke` 运行时生成，不纳入仓库） |

## 多语言机制

- 源字符串（英文）直接作为查表键，界面代码通过 `T("...")` 取当前语言译文；当前语言缺项或空译文时回退英文。
- 语言包为 UTF-8 JSON：

```json
{
  "code": "zh_CN",
  "name": "简体中文",
  "authors": "BigChungusqi, deepseek",
  "version": "1.0",
  "strings": { "&File": "&文件", "&New Sprite": "&新建精灵" }
}
```

- 内置 `en`（274 条）与 `zh_CN`（274 条，全部已翻译）随程序资源打包；
- 外部语言包放在 `<exeDir>/lang/<code>.json`，同名 `code` 覆盖内置包；
- **系统语言检查**：启动时读取 `QLocale::system()`（优先 `uiLanguages()`，再退回 `name()`），按地区/语言前缀匹配可用语言包；
  未设置 `CONFIG/Language` 时自动显示系统对应语言；**Language** 菜单顶部显示 `System language: <系统区域> (<匹配语言>)`，
  并在匹配的语言项后标注 `[system]`；
- 主菜单 **Language（语言）** 列出全部可用语言（单项勾选切换，界面即时重译并写入 `GoldSrcSpr.ini` 的 `CONFIG/Language`）；
- 菜单项 **Language Maker...（多语言制作器）** 打开制作器，**Open language folder** 打开外部语言目录。

### 多语言制作器使用

1. `Language` → `Language Maker...`。
2. 顶部选择现有语言编辑，或点击 **New language** 新建（填写 Code / Display name / Authors / Version）。
3. 左侧表格列出全部 274 条原文与译文；可用搜索框按原文/译文筛选，或勾选 **Only untranslated entries** 只看未翻译项。
4. 选中条目后在右侧修改译文，点击 **Apply translation** 更新（占位符 `%1`、`%2`、`%d` 需保留；留空表示回退英文）。
5. **Save file** 保存到 `lang/<code>.json`；**Save As...** 导出到任意 JSON；**Apply language** 保存到程序 `lang/` 目录并立即切换界面到该语言（对话框关闭后主窗口已重译）。
6. 删除外部语言文件可用 **Delete file**（内置语言需先生成外部覆盖文件后才可删除覆盖）。

## 还原功能

- 启动：300×200 无边框置顶启动画面（新绘制的 GoldSrcSpr 1.0 图，无原版标识/版权/链接），TimerSplash 1200ms 自动关闭，
  点击或开始加载时提前关闭。
- 主窗口：`GoldSrcSpr 1.0 - <file>` 标题、File/Edit/Frame/Sequence/Preview/Language/Help 菜单、工具栏、帧瓦片列表、
  帧列表右键菜单（自绘 `Frame Index <%d>` 标题、Copy、Single selection 的 BMP/TGA、Multiple selection 的动画 GIF/BMP 数组，按帧数动态启用）、
  Preview（1:1 / 适应 / 完整 + 100ms 动画）、Information（类型/格式/尺寸/帧数/包围半径）、底部提示与 `[FS]`/`[PAK]` 状态
  （初始保留 DFM 的 `[FAT]`）；加载精灵时切换 StatusBar 的 `loading` 页（`Loading sprite...` + 进度条），完成后返回 `default` 页。
- 全局进度窗体 `TProgressForm`：`&Progress` 分组框、`edInfo` 只读状态框与 `ProgressBar`，PAK 批量导出显示
  `Exporting files from pack...` 与逐条 `Extracting ...`，点击 `&Cancel` 中止后续提取。
- 文件：打开 `.spr`、文件夹内上一张/下一张（Q/W）循环、下拉列表跳转、最近文件（最多 5 条，`GoldSrcSpr.ini`）、
  打开/关闭/显示 PAK 浏览器、从 PAK 加载并导航。
- PAK 浏览：`&File`（Open.../Close）与 `&Object`（Save object.../Export object(s)...）菜单栏、工具栏与列表右键菜单、
  树节点点击显示 `Format_FileSize` 文件夹与选中条目大小汇总、双击树节点打开 `.spr` 并关闭浏览窗口。
- 导出：单帧 BMP/TGA、复制帧到剪贴板、多选帧合并 GIF、多帧导出多个 BMP（`%d` 模板）、整段 QC 反编译、整段动画 GIF。
- 调色板：256 色查看、Hex/RGB 显示、RAW 768B 与 JASC-PAL 导出。
- 新建向导：6 页（Welcome / Prepare / Kind / Status / **Compile** / Finished），从头创建或读取 `.qc`；
  位图列表增删/上下移/排序/预览；4 种纹理格式、5 种精灵类型、活动帧；尺寸警告（非 8 的倍数、超过 256 像素）；
  Compile 页显示 `Compilation progress` 进度条并自动进入 Finished，编译写出 `.spr`。
- 配置/关于/帮助：注册/注销 `.spr` 关联（ProgID `GoldSrcSpr.spr`）、清空最近文件、新关于对话框；HTML 手册菜单及工具栏按钮已删除。

## 与原始程序的已知差异

1. `.spr` 帧数据严格按原始程序未压缩格式读写，不兼容 GoldSrc 标准 RLE（原始程序同样不支持）。
2. GIF 编码器为重新实现，视觉与帧序一致，但不保证与原始内嵌 RxGIF 输出逐字节相同。
3. 文件关联写入 `HKCU/HKCR` 的 `GoldSrcSpr.spr` ProgID 与 `_auto_file` 键，语义等价但注册表值细节略有简化。
4. QC 导出按逆向结论写出 `$frame 帧号 0 0 0`；自身解析 QC 时忽略 `$frame` 附加参数，按 `$load` 顺序编译。
5. 配置文件名改为 `GoldSrcSpr.ini`（原名 `SprExplo.ini`）。
6. 启动画面为重新绘制的 GoldSrcSpr 1.0 图（尺寸与显示时机按 `TSPLASH.dfm` / `TimerSplash` 还原），未复用原版含旧名称与版权的位图。

## 自测

```bash
cd build_static
./core_test.exe "<sample.spr>"
./ui_smoke.exe "<sample.spr>" "<shots_dir>"
```

静态版本无需设置 `QT_QPA_PLATFORM_PLUGIN_PATH` / `QT_PLUGIN_PATH`，也无需 Qt DLL 在 `PATH` 中。

`ui_smoke` 覆盖：系统语言检测与映射（含 `detectSystemLanguage`、Language 菜单系统语言提示与 `[system]` 标记）、
HTML 菜单移除、启动画面（尺寸/无边框/置顶/1200ms 自动关闭/点击关闭）、全局进度窗体（DFM 布局/Start/SetText/Cancel/Finish 与
PAK 批量导出中途取消）、主窗体与 StatusBar `loading` 页及 `[FS]`/`[PAK]` 状态、帧列表右键菜单（标题/子菜单/动态启用）、
新建向导（BMP 与 QC 两条路径及 6 页 Compile 进度）、PAK 浏览（菜单栏/大小汇总/树双击开图并关闭窗口）、导航、导出、调色板、
预览、关于（校验作者/逆向说明/已移除旧内容与链接）、中文切换、界面实时重译、多语言制作器新建语言→翻译→应用→运行时生效→恢复英文。
