English | [简体中文](README_zh_CN.md)

# GoldSrcSpr — A Reverse-Engineered Reimplementation of SprExplorer.exe (Qt / MinGW / CMake)

**GoldSrcSpr** is a clean-room, functional reimplementation of the original `SprExplorer.exe`
(Wrench Software, 2003, native Delphi 7 PE32), rebuilt with modern C++17 and Qt 6 Widgets.
It is based on a fresh reverse-engineering effort using Ghidra and its reports
(516 application functions, 10 DFM forms, RTTI event bindings, and `.spr` / `.pak` / GIF / QC / palette behavior).

- Application: **GoldSrcSpr**, version **1.0** (`GoldSrcSpr.exe`, with Windows version resource `1.0.0.0`)
- Authors: **BigChungusqi, deepseek**
- The About dialog removes all original content and web links; it only states that this program is a
  reimplementation based on reverse engineering `SprExplorer.exe` (shows `Version 1.0`).
- Added: **multilingual UI** (English / Simplified Chinese, switchable at runtime) +
  **Language Maker** (visual editor to create, edit, save, and apply language packs).

## Build Environment

| Component | Version |
|---|---|
| Qt (static) | 6.11.1 (built from `qtbase` with `-static -static-runtime`) |
| MinGW | GCC 13.1.0 (MinGW-w64) |
| CMake | 3.30.5 |
| Ninja | 1.12.1 |

### Build a Static Qt 6 (one-time, installs to `<QtStaticPrefix>`)

```bash
mkdir -p <QtStaticBuild> && cd <QtStaticBuild>
export PATH="<MinGW>/bin:<Ninja>:<CMake>/bin:$PATH"
"<QtSrc>/qtbase/configure.bat" -prefix "<QtStaticPrefix>" \
  -static -static-runtime -release -opensource -confirm-license -nomake examples -nomake tests
ninja -j6
cmake --install .
```

### Build GoldSrcSpr (fully statically linked)

```bash
cmake -S . -B build_static -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="<QtStaticPrefix>" \
  -DCMAKE_MAKE_PROGRAM="<Ninja>/ninja.exe" \
  -DCMAKE_CXX_COMPILER="<MinGW>/bin/g++.exe"
cmake --build build_static -j4
```

`CMakeLists.txt` automatically adds `-static -static-libgcc -static-libstdc++` under MinGW and,
when a static Qt kit is detected, imports the Windows, Offscreen, and GIF plugins directly into
the executable via `qt_import_plugins()`. The resulting `build_static/GoldSrcSpr.exe` is a
**single ~47 MB file** that depends only on Windows system DLLs (KERNEL32, USER32, GDI32,
SHELL32, ADVAPI32, OLE32, d3d11, dwmapi, etc.) — **no Qt DLLs, MinGW runtime DLLs, or external plugin directories**.

The standalone `dist/` folder contains only:

```
dist/
  GoldSrcSpr.exe     # statically linked single file, version 1.0
  lang/              # external language pack directory (may be empty; en / zh_CN are built in)
```

Run it directly:

```bat
dist\GoldSrcSpr.exe
dist\GoldSrcSpr.exe sample.spr
dist\GoldSrcSpr.exe some.pak
```

## Project Layout

| Path | Description |
|---|---|
| `src/main.cpp` | Entry point, light Fusion theme, I18n initialization, exception handling |
| `src/i18n.*` | Localization core: built-in `:/lang/en.json`, `:/lang/zh_CN.json`; external `<exeDir>/lang/*.json` override/extend them; `T("source")` looks up the active language, falling back to English |
| `src/langmaker.*` | Language Maker dialog: language selection, metadata, string table, search / untranslated-only filter, per-entry editing, save / save as / apply |
| `src/aboutdialog.*` | New About dialog: GoldSrcSpr name, reverse-engineering note, authors BigChungusqi / deepseek, tech stack; no original content or links |
| `src/mainwindow.*` | Main window: menus (including Language), toolbar, frame tile list, animation preview, information panel, recent files (`GoldSrcSpr.ini`), live UI retranslation |
| `src/sprformat.*` | `IDSP` v2 `.spr` reading/writing and frame rendering (normal / additive / indexalpha / alphatest) |
| `src/spritecompiler.*` | Sprite compilation: 256-color palette from the active frame, alphatest transparent bottom-right pixel mapped to index 255, `0.3R+0.6G+0.1B` nearest color, radius, origin `-(w/2)` |
| `src/pakarchive.*` | Reading and extracting `PACK` headers with 64-byte directory entries |
| `src/gifencoder.*` | Self-implemented GIF89a/LZW encoder (single frame and NETSCAPE2.0 looping animation) |
| `src/exporters.*` | 24bpp BMP/TGA, QC decompilation, RAW 768-byte / JASC-PAL palette export |
| `src/compilewizard.*` | New-sprite wizard (Welcome → Prepare → Kind → Status → **Compile** → Finished) and `.qc` parsing; `preloadQc()` pre-loads a QC script |
| `src/pakform.*` | PAK browser (directory tree + list + export/save-as/open; batch export wired to the global progress form) |
| `src/splashscreen.*` | Splash screen (300×200, borderless, always on top, newly drawn GoldSrcSpr 1.0 art, auto-closes after 1200 ms via TimerSplash) |
| `src/progressform.*` | Global progress form `TProgressForm` (379×120, `&Progress` / `edInfo` / `ProgressBar` / `&Cancel`, cancelable batch export) |
| `src/palettedialog.*` | Palette viewer and exporter |
| `src/previewdialog.*`, `src/previewcanvas.*` | Full preview window (play/pause) |
| `src/configdialog.*` | Configuration dialog (register/unregister `.spr` association, clear recent files) |
| `src/exportbmpdialog.*` | Multi-BMP export (directory + `%d` template validation) |
| `lang/en.json`, `lang/zh_CN.json` | Built-in language pack sources (compiled into the app via `resources.qrc`) |
| `tests/core_test.cpp` | Core format/compiler/encoder/PAK self-test (55 checks) |
| `tests/ui_smoke.cpp` | GUI smoke test covering all windows, language switching, and Language Maker end-to-end, with screenshot output |
| `GoldSrcSpr.rc` | Windows version resource (FileVersion / ProductVersion = 1.0) |
| `shots/` | GUI test screenshots (generated by `ui_smoke` at runtime; not included in the repository) |

## Localization

- English source strings are used directly as lookup keys; UI code calls `T("...")` to fetch the active
  translation, falling back to English when a key is missing or empty.
- Language packs are UTF-8 JSON:

```json
{
  "code": "zh_CN",
  "name": "简体中文",
  "authors": "BigChungusqi, deepseek",
  "version": "1.0",
  "strings": { "&File": "&文件", "&New Sprite": "&新建精灵" }
}
```

- Built-in `en` (274 entries) and `zh_CN` (274 entries, fully translated) are bundled as resources.
- External packs go in `<exeDir>/lang/<code>.json`; a matching `code` overrides the built-in pack.
- **System language detection**: on startup, `QLocale::system()` is queried (`uiLanguages()` first,
  then `name()`) and matched against available packs by locale or language prefix. When
  `CONFIG/Language` is unset, the OS language is selected automatically. The **Language** menu
  displays `System language: <locale> (<matched pack>)` at the top and tags the matching entry with `[system]`.
- The **Language** menu lists all available packs (single-selection checkable items, live UI
  retranslation, persisted to `CONFIG/Language` in `GoldSrcSpr.ini`).
- **Language Maker...** opens the visual editor; **Open language folder** opens the external pack folder.

### Using Language Maker

1. `Language` → `Language Maker...`.
2. Select an existing language to edit, or click **New language** (fill in Code / Display name / Authors / Version).
3. The left table lists all 274 source strings and translations; use the search box to filter by
   source/translation, or check **Only untranslated entries**.
4. Select an entry, edit its translation on the right, and click **Apply translation**
   (keep placeholders such as `%1`, `%2`, `%d`; leave blank to fall back to English).
5. **Save file** writes `lang/<code>.json`; **Save As...** exports to any JSON path;
   **Apply language** saves to the application's `lang/` directory and immediately switches the UI
   (the main window is retranslated once the dialog closes).
6. **Delete file** removes an external pack (built-in languages require an external override first).

## Implemented Features

- **Startup**: 300×200 borderless, always-on-top splash with newly drawn GoldSrcSpr 1.0 art (no
  original branding, copyright, or links); auto-closes after 1200 ms, or early on click / load start.
- **Main window**: `GoldSrcSpr 1.0 - <file>` title; File / Edit / Frame / Sequence / Preview /
  Language / Help menus; toolbar; frame tile list; frame-list context menu (owner-drawn
  `Frame Index <%d>` header, Copy, Single selection BMP/TGA, Multiple selection animated GIF /
  BMP array, enabled dynamically by selection and frame count); Preview (1:1 / Fit / Full +
  100 ms animation); Information (type / format / dimensions / frame count / bounding radius);
  hint bar and `[FS]` / `[PAK]` status (initial `[FAT]` from the DFM). Loading a sprite switches
  the StatusBar to its `loading` page (`Loading sprite...` + progress bar) and back to `default` when done.
- **Global progress form `TProgressForm`**: `&Progress` group box, read-only `edInfo`, and
  `ProgressBar`; PAK batch export shows `Exporting files from pack...` and per-file
  `Extracting ...`; `&Cancel` aborts further extraction.
- **Files**: open `.spr`, previous/next sprite in folder (Q/W, wrapping), combo-box jump,
  recent files (up to 5, stored in `GoldSrcSpr.ini`), open/close/show PAK browser, load and
  navigate entries from a PAK.
- **PAK browsing**: `&File` (Open.../Close) and `&Object` (Save object.../Export object(s)...)
  menu bar, toolbar, and list context menu; clicking a tree node shows `Format_FileSize`
  folder and selected-entry size summaries; double-clicking a tree node opens the `.spr` and
  closes the browser window.
- **Export**: single-frame BMP/TGA, copy frame to clipboard, merge selected frames into GIF,
  export multiple BMPs (`%d` template), decompile a whole sequence to QC, export animated GIF.
- **Palette**: 256-color viewer with Hex/RGB display; RAW 768-byte and JASC-PAL export.
- **New sprite wizard**: 6 pages (Welcome / Prepare / Kind / Status / **Compile** / Finished),
  from scratch or from a `.qc` script; bitmap list add/remove/move/sort/preview; 4 texture
  formats, 5 sprite types, active frame; dimension warnings (not a multiple of 8, over 256 px);
  the Compile page shows a `Compilation progress` bar and advances to Finished automatically.
- **Config / About / Help**: register/unregister `.spr` association (ProgID `GoldSrcSpr.spr`),
  clear recent files, new About dialog; the HTML manual menu and toolbar button have been removed.

## Known Differences from the Original

1. `.spr` frame data is read/written strictly in the original program's uncompressed format;
   standard GoldSrc RLE is not supported (the original does not support it either).
2. The GIF encoder is a fresh implementation: visually and frame-order equivalent, but not
   guaranteed to be byte-for-byte identical to the original embedded RxGIF output.
3. File association writes `HKCU/HKCR` with the `GoldSrcSpr.spr` ProgID and `_auto_file` key;
   semantically equivalent, with slightly simplified registry values.
4. QC export writes `$frame <index> 0 0 0` per reverse-engineering findings; QC import ignores
   extra `$frame` arguments and compiles in `$load` order.
5. The settings file is renamed to `GoldSrcSpr.ini` (originally `SprExplo.ini`).
6. The splash artwork is newly drawn for GoldSrcSpr 1.0 (size and timing follow `TSPLASH.dfm` /
   `TimerSplash`); the original bitmap containing legacy branding and copyright was not reused.

## Self-Tests

```bash
cd build_static
./core_test.exe "<sample.spr>"
./ui_smoke.exe "<sample.spr>" "<shots_dir>"
```

The static build needs neither `QT_QPA_PLATFORM_PLUGIN_PATH` / `QT_PLUGIN_PATH` nor Qt DLLs on `PATH`.

`ui_smoke` covers: system language detection and mapping (`detectSystemLanguage`, Language menu
system-language notice and `[system]` tag), HTML menu removal, splash screen (size / borderless /
always-on-top / 1200 ms auto-close / click-to-close), global progress form (DFM layout /
Start / SetText / Cancel / Finish and mid-batch PAK export cancellation), main window and StatusBar
`loading` page with `[FS]` / `[PAK]` status, frame-list context menu (header / submenus / dynamic
enablement), new-sprite wizard (both BMP and QC paths with the 6-page Compile progress), PAK
browser (menu bar / size summaries / tree double-click to open and close), navigation, export,
palette, preview, About (authors / reverse-engineering note / removal of original content and
links), Chinese switching, live UI retranslation, and Language Maker end-to-end
(create language → translate → apply → runtime effect → restore English).
