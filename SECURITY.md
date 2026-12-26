# Security Policy

## Security Model

BatteryInfo is designed with a minimal attack surface:

- **Read-only local queries**: Reads battery and power status strictly via documented Windows Win32 APIs (`SetupAPI`, `DeviceIoControl`, `GetSystemPowerStatus`, `PowrProf`).
- **No elevated privileges**: Runs under standard user permissions without UAC elevation.
- **No network access**: Does not open sockets, send telemetry, or check for updates online.
- **No persistent writes**: Does not write to the filesystem or Windows Registry (clipboard copy only happens on explicit user action).
- **Binary & DLL hardening**: Compiled with `/GS`, `/guard:cf` (Control Flow Guard), `/CETCOMPAT` (Intel CET Shadow Stack), ASLR (`/DYNAMICBASE` + `/HIGHENTROPYVA`), and DEP (`/NXCOMPAT`). Non-KnownDLLs (`setupapi.dll`, `powrprof.dll`, `dwmapi.dll`) are delay-loaded after `SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32)` to prevent DLL preloading attacks (e.g., when launched from `Downloads`).

## Reporting a Vulnerability

If you discover a security vulnerability (such as a buffer overflow in IOCTL parsing or memory safety issue), please **do not** open a public issue with exploit details. Instead:

- Use GitHub's **Private Vulnerability Reporting** ("Security" tab → "Report a vulnerability") on this repository.
- Include steps to reproduce, Windows version, and build commit/version.

We will acknowledge reports as quickly as possible and coordinate a fix and release.
