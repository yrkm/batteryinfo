# BatteryInfo

[English](README.md) | [日本語](README.ja.md)

A tiny, instant-launch, single-executable Windows utility for checking laptop battery health, wear level, and real-time power status at a glance.

Built from scratch in **C++20** with **pure Win32 API & GDI** (no Electron, no WebView2, no .NET runtime, no GDI+, no VC++ redistributable required).

<img width="562" height="578" alt="image" src="https://github.com/user-attachments/assets/547413a2-c5b9-4a9f-a4a6-0699ebff7a65" />

## Highlights

- **Single Portable EXE (~200 KB)**: Statically linked (`/MT`) with zero external dependencies beyond standard Windows system DLLs. No self-extraction delay on launch.
- **Ultra-Low Memory Footprint (~1.8 MB Private Working Set)**: Uses pure Win32 GDI with custom anti-aliased rounded-card rendering and cached ClearType fonts.
- **Health & Wear at a Glance**: Displays battery health percentage (Full Charge vs. Design Capacity), wear rate, lost capacity (Wh), and cycle count prominently at the top.
- **Human-Friendly Metrics**:
  - Intuitive `Wh`, `W`, `V`, and estimated `A` units alongside raw `mWh` / `mW`
  - Estimated time remaining and estimated time to full charge
  - Clear status labels including AC-connected battery protection / paused charging
  - Expanded chemistry names (e.g., `Li-Polymer`, `Li-Ion`), active Windows power plan, Battery Saver indicator, and multi-battery tabs (shown only when 2+ batteries are present)
- **Modern Native Experience**: Follows Windows 10/11 Light/Dark theme automatically, Per-Monitor DPI V2 crisp rendering, instant updates on AC plug/unplug (`WM_POWERBROADCAST`), and one-click summary copy.
- **Multi-Language Built-In**: Automatically detects your Windows UI language and supports runtime switching between **English**, **日本語**, **简体中文**, **繁體中文**, and **한국어**.
- **Privacy & Safety**: No administrator privileges required, no network access, no telemetry, no registry writes.

## Keyboard Shortcuts & CLI Options

| Shortcut | Action |
| :--- | :--- |
| `F5` | Refresh battery information immediately |
| `Ctrl + C` | Copy formatted battery report to clipboard |
| `Esc` | Close the application |

You can also force a specific startup language via command-line flag:

```powershell
BatteryInfo.exe --lang=en     # English
BatteryInfo.exe --lang=ja     # Japanese
BatteryInfo.exe --lang=zh-cn  # Simplified Chinese
BatteryInfo.exe --lang=zh-tw  # Traditional Chinese
BatteryInfo.exe --lang=ko     # Korean
```

## Building from Source

### Prerequisites
- Windows 10 / 11 (x64)
- Visual Studio 2022 (or Build Tools for Visual Studio) with **Desktop development with C++**

### Quick Build (PowerShell)
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Config Release
```
The single executable is generated at `build\Release\BatteryInfo.exe`.

### Build with CMake
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## Contributing & Adding Translations

Contributions are welcome! All UI strings live in a single static table in [`src/i18n.cpp`](src/i18n.cpp), making it easy to add or refine languages while keeping the binary tiny and self-contained. See [CONTRIBUTING.md](CONTRIBUTING.md) for details.

## License

Copyright (c) 2026 yrkm  
This project is licensed under the [MIT License](LICENSE).
