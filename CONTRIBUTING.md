# Contributing to BatteryInfo

Thank you for your interest in contributing to BatteryInfo!

## Design Principles

Please keep these core goals in mind when proposing changes:

1. **Tiny Single Executable**: Keep the Release binary compact (~200–300 KB) with static CRT (`/MT`) and zero third-party runtime dependencies.
2. **Instant Startup & Low Memory**: Avoid heavy frameworks (GDI+, Direct2D, WebView2, `.NET`, `<iostream>`/`<sstream>`). Prefer pure Win32 API and GDI.
3. **Clean-Room Implementation**: All code must be original or compatibly licensed under MIT.
4. **No Admin Privileges or Network Access**: The tool should remain strictly read-only, local, and safe to run on any Windows PC.

## Development & Build

```powershell
# Release build + unit tests (/W4 /WX)
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Config Release -Test

# Debug build
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Config Debug
```

Before opening a pull request, please verify:
- Zero compiler warnings at `/W4` in Release mode.
- The UI renders cleanly at 100% and 125%+ DPI in both Light and Dark themes without text clipping.
- Binary size and Private Working Set remain lightweight.

## Adding or Updating a Language

1. Add a new enumerator to `binfo::Language` in `src/i18n.h` (before `Count`).
2. Add a `LocalizedStrings` table entry in `src/i18n.cpp` and pick a native Windows UI font (`uiFontName`).
3. Update `DetectSystemLanguage()`, `TryParseLanguageArg()`, and `GetStrings()` in `src/i18n.cpp`.
4. Test the UI visually by launching `BatteryInfo.exe --lang=<code>` to confirm no labels clip or overlap.

## Pull Request Checklist

- [ ] Code builds cleanly with `build.ps1 -Config Release` (`/W4`, zero warnings).
- [ ] Tested on Windows 10/11 (including Light/Dark theme or `--lang=` if UI changed).
- [ ] New files include `// SPDX-License-Identifier: MIT`.
- [ ] Documentation (`README.md` / `CHANGELOG.md`) updated if needed.
