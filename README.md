# Code::Blocks 25.03 Turbo (Windows x64)

An unofficial performance-, theming-, and competitive-programming-focused fork of **Code::Blocks 25.03**.  
The full patched IDE source tree is included directly in [`codeblocks/`](codeblocks/) alongside the custom launcher ([`launcher/`](launcher/)), native CP Test Runner plugin ([`plugins/cp_runner/`](plugins/cp_runner/)), upgraded Console Runner ([`runner/`](runner/)), and Windows packaging scripts ([`scripts/windows/`](scripts/windows/), [`packaging/windows/`](packaging/windows/)).

## Key Improvements
- **Instant Cold Start (~1 s):** Minimal lazy lexer & compiler XML loading, cached compiler version and XML `<if exec="...">` checks, trimmed RAM ZIP resource cache + pre-rendered PNG fast-path, deferred Squirrel VM & project wizards, and zero-flicker Frame 1 layout loading.
- **Full-App 30-Theme Engine & VS Code-Grade C++ Highlighting:** 18 Dark Themes (`One Dark Pro`, `VS Code Dark Modern`, `Tokyo Night`, `Catppuccin`, `Dracula`, `Gruvbox Dark`, etc.) + 12 Light Themes covering the main frame, Win32 DWM title bar, custom-painted menu bar, AUI docks/tabs, logs, status bar, Start Here page, and Settings/property-grid dialogs, alongside semantic C++ token classification in `LexCPP.cxx`.
- **CP Test Runner (`F6`) & Console Runner:** Built-in 3-pane Input / Actual / Expected test runner with millisecond timing, Peak RAM reporting, TLE guard, and `AC` / `WA` / `TLE` / `RE` verdicts.
- **43 Compilers Ready Without Startup Lag:** Lazily registers all built-in and XML compiler definitions when opening `Settings -> Compiler` or `Project -> Build options`, and auto-detects portable `MinGW\` folders placed next to the IDE (`..\MinGW`).
- **True Portable Mode:** Place an empty `portable.flag` file beside `CodeBlocks-Turbo.exe` (included automatically in Portable `.zip` releases) to keep all settings isolated in `<app>\config\`.
- **Clean Exit & Instant-Open Tray Mode:** Fixes upstream `GetNextVisible()` shutdown debug assert and background thread hangs for fast `Exit Completely`.

## Editor preferences

- To assign a keyboard shortcut to a menu command, open **Settings → Editor → Keyboard shortcuts**.
- To change the line number background, open **Settings → Environment → Colours** and select **Editor : Line numbers background colour**. **Reset** restores the default for the current app theme.
- To change the text background for C/C++, open **Settings → Editor → Syntax highlighting**, choose **C/C++**, select **Default**, and change **Background**.

## Windows x64 Release Downloads
| Package | Format | Compiler Included | Ideal For |
|---|---|---|---|
| `CodeBlocks-25.03-Turbo-<ver>-win64-setup.exe` | Windows Installer | No | Clean installation with Start Menu/Desktop shortcuts and `.cpp`/`.c`/`.h`/`.cbp` associations |
| `CodeBlocks-25.03-Turbo-<ver>-win64-mingw-setup.exe` | Windows Installer | Yes (WinLibs MinGW-w64 UCRT) | One-click full C/C++ IDE + `g++`/`gcc`/`gdb` installation on fresh Windows 10/11 PCs |
| `CodeBlocks-25.03-Turbo-<ver>-win64-portable.zip` | Portable `.zip` | No | Extract & run `CodeBlocks-Turbo.exe` on PCs that already have MinGW/Clang (config stays in `config\`) |
| `CodeBlocks-25.03-Turbo-<ver>-win64-mingw-portable.zip` | Portable `.zip` | Yes (WinLibs MinGW-w64 UCRT) | USB drives & zero-setup CP machines; extract & compile right out of the box |

## Building from Source on Windows (MSYS2 UCRT64)
1. Install MSYS2 UCRT64 toolchain, autotools, Python 3, `zip`, `mingw-w64-ucrt-x86_64-tinyxml`, `mingw-w64-ucrt-x86_64-drmingw`, `mingw-w64-ucrt-x86_64-wxwidgets3.2-msw`, and `mingw-w64-ucrt-x86_64-wxwidgets3.2-msw-cb_headers`.
2. Clone and build directly from [`codeblocks/`](codeblocks/):
   ```bash
   git clone https://github.com/chillguy2k9/CodeBlocks-25.03-Turbo.git
   cd CodeBlocks-25.03-Turbo
   bash scripts/windows/build_all.sh
   ```
3. Package Setup `.exe` (requires Inno Setup 6) and Portable `.zip` files:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File scripts/windows/package_windows.ps1 `
     -StageDir work/stage -OutDir dist -Version 25.03-turbo.1
   ```
   Pass `-MinGWDir C:\path\to\mingw64` to also generate `-mingw-portable.zip` and `-mingw-setup.exe`.

## License & Upstream Attribution
- Code::Blocks 25.03 Turbo is licensed under the **GNU General Public License v3.0** ([LICENSE](LICENSE)); the Code::Blocks SDK is licensed under **LGPL-3.0**.
- Upstream Code::Blocks authors are credited in [AUTHORS.upstream](AUTHORS.upstream).
- Bundled runtime and third-party library notices are listed in [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt).
