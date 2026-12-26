# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-12-26

### Added
- Initial open-source release of **BatteryInfo**.
- Win32 Battery Driver IOCTL (`SetupDiGetClassDevs`, `IOCTL_BATTERY_QUERY_*`) and Power API integration with no administrator privileges required.
- Modern, compact UI rendered with pure Win32 GDI and custom SDF anti-aliased shapes (~200 KB single EXE, ~1.8 MB private working set).
- Prominent battery health, wear rate, lost capacity (Wh), and cycle count hero card.
- Real-time charge level, estimated remaining / time-to-full calculation, power rate (W/mW), estimated current (A), voltage (V), and AC-paused protection state detection.
- Collapsible details section (manufacturer, model, chemistry, serial number, active power plan, temperature, manufacture date, alert thresholds).
- Automatic Windows Light/Dark mode switching, Per-Monitor DPI V2 support, multi-battery tab switching, instant AC plug/unplug refresh, and one-click clipboard report copy.
- Built-in multi-language support with automatic OS language detection and runtime switcher: English, Japanese, Simplified Chinese, Traditional Chinese, and Korean (`--lang=` CLI override supported).
