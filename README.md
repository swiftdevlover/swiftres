# SwiftRes

A lightweight Windows application for quickly switching between custom screen resolutions using keyboard shortcuts.
  >vibecoded!!

## Virustotal

Swiftres contains no viruses. You can check in this [Virustotal](https://www.virustotal.com/gui/file/e8fedab87b7bbc926f6696616ec4cc22569c6e7ce217f23d14bb321bd0ffc6a7) result or Check for yourself

## Features

- **Custom Resolutions** – Add and remove your own resolution profiles.
- **Global Hotkeys** – Apply resolutions using customizable keyboard shortcuts.
- **System Tray** – Minimize the application to the system tray.
- **Save Settings** – Automatically saves profiles and hotkeys in `settings.ini`.
- **Lightweight** – Built with native C++ and the Windows API. Takes only 1.5-3 Mb.

## Default Resolution Profiles

| Resolution | Hotkey |
|---|---|
| 1568 × 1080 | Ctrl + Alt + F5 |
| 1440 × 1080 | Ctrl + Alt + F6 |
| 1280 × 1080 | Ctrl + Alt + F7 |
| 1080 × 1080 | Ctrl + Alt + F9 |

## Requirements

- Windows 10 or Windows 11
- Compatible display and graphics driver
- MinGW-w64 (UCRT64) for compiling from source

## Build Instructions

1. Install MSYS2 and the UCRT64 GCC compiler.
2. Clone or download this repository.
3. Open the MSYS2 UCRT64 terminal.
4. Navigate to the project folder:

```bash
cd /c/Users/YourName/Desktop/ResolutionSwitcher
```

5. Run the build script:

```bash
./build.bat
```

6. After a successful build, run `ResolutionSwitcher.exe`.

## Project Structure

```text
ResolutionSwitcher/
├── src/
│   └── main.cpp
├── build.bat
├── README.md
└── settings.ini
```

## Usage

1. Open Resolution Switcher.
2. Select or add a resolution profile.
3. Assign a keyboard shortcut.
4. Press the shortcut to apply the resolution.
5. Close the window to minimize it to the system tray.

## Notes

- Available resolutions depend on your monitor and graphics driver.
- Some resolution changes may not be supported by every display.
- Profiles and settings are stored locally in `settings.ini`.

## License

This project is licensed under the MIT License.

Copyright (c) [2026] [vcswu]

See the [LICENSE](LICENSE) file for details.

---

**Resolution Switcher**

*Switch your screen resolution quickly and easily.*

