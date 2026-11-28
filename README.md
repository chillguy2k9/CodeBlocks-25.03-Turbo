# Code::Blocks 25.03 Turbo

An unofficial performance-, theming-, and competitive-programming-focused fork built from upstream **Code::Blocks 25.03** (`codeblocks_25.03.tar.xz`).

## Key Improvements
- **Instant Cold Start (~1 s on Windows):** Minimal lazy lexer & compiler XML loading, cached compiler version and XML `<if exec="...">` checks, trimmed RAM ZIP resource cache + pre-rendered PNG fast-path, deferred Squirrel VM & project wizards, and zero-flicker Frame 1 layout loading.
- **Full-App 30-Theme Engine & VS Code-Grade C++ Highlighting:** 18 Dark Themes (`One Dark Pro`, `VS Code Dark Modern`, `Tokyo Night`, `Catppuccin`, `Dracula`, `Gruvbox Dark`, etc.) + 12 Light Themes covering the main frame, title bar, menu bar, AUI docks/tabs, logs, status bar, Start Here page, and Settings/property-grid dialogs, alongside semantic C++ token classification in `LexCPP.cxx`.
- **CP Test Runner (`F6`) & Console Runner:** Built-in 3-pane Input / Actual / Expected test runner with millisecond timing, Peak RAM reporting, TLE guard, and `AC` / `WA` / `TLE` / `RE` verdicts.
- **43 Compilers Ready Without Startup Lag:** Lazily registers all built-in and XML compiler definitions when opening `Settings -> Compiler` or `Project -> Build options`, and auto-detects portable `MinGW\` folders placed next to the IDE (`..\MinGW`).
- **True Portable Mode:** Place an empty `portable.flag` file beside `CodeBlocks-Turbo.exe` (included automatically in Portable `.zip` releases) to keep all settings isolated in `<app>\config\`.
- **Clean Exit & Instant-Open Tray Mode:** Fixes upstream `GetNextVisible()` shutdown debug assert and background thread hangs for fast `Exit Completely`.

## Planned Release Editions
| Platform | Package | Compiler Included | Notes |
|---|---|---|---|
| Windows x64 | `*-win64-portable.zip` | No | Extract & run `CodeBlocks-Turbo.exe` (config stays in `config\`) |
| Windows x64 | `*-win64-mingw-portable.zip` | Yes (MinGW-w64) | Zero-setup portable IDE + `g++`/`gcc`/`gdb` in `MinGW\` |
| Windows x64 | `*-win64-setup.exe` | No | Inno Setup installer with shortcuts & file associations |
| Windows x64 | `*-win64-mingw-setup.exe` | Yes (MinGW-w64) | Full Windows installer with bundled `MinGW\` toolchain |
| Linux x64 | `*-linux-x86_64.AppImage` / `.deb` | Standard / +GCC | *Next milestone* |

## Building on Windows (MSYS2 UCRT64)
1. Install MSYS2 UCRT64 toolchain, autotools, Python 3, `zip`, and `mingw-w64-ucrt-x86_64-wxwidgets3.2-msw`.
2. Build stage directory:
   ```bash
   bash scripts/windows/build_all.sh
   ```
3. Package Portable `.zip` (and Setup `.exe` if Inno Setup 6 is installed):
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File scripts/windows/package_windows.ps1 `
     -StageDir work\stage -OutDir dist -Version 25.03-turbo.1
   ```
   Pass `-MinGWDir C:\path\to\mingw64` to also generate `-mingw-portable.zip` and `-mingw-setup.exe`.

## License & Upstream Attribution
- Code::Blocks 25.03 Turbo is licensed under the **GNU General Public License v3.0** ([LICENSE](LICENSE)); the Code::Blocks SDK is licensed under **LGPL-3.0**.
- Upstream Code::Blocks authors are credited in [AUTHORS.upstream](AUTHORS.upstream).
- Bundled runtime and third-party library notices are listed in [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt).
