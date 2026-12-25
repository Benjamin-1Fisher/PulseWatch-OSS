# PulseWatch

**A live RAM monitor in C11** · Windows x64 · macOS 12+ (Intel and Apple Silicon) · Linux x64

[Downloads](#downloads) · [Build from source](#build-instructions) · [Architecture](#architecture) · [Tests](#testing) · [MIT license](LICENSE)

PulseWatch shows live RAM usage next to the Windows clock or in the Mac menu bar. Click the percentage to see the last 60 readings, memory totals and alert controls. The desktop apps use native windows and read memory directly from the OS.

## Downloads

### Mac

<a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/macos-v1.1.0/PulseWatch-macOS-universal.zip"><img src="docs/download-mac.svg" alt="Download PulseWatch for Mac (ZIP)" width="320"></a>

**macOS Monterey 12 or later.** The same download works on Intel Macs and Apple Silicon Macs.

[Direct ZIP download](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/macos-v1.1.0/PulseWatch-macOS-universal.zip) · [SHA-256](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/macos-v1.1.0/PulseWatch-macOS-universal.zip.sha256) · [Mac release notes](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/tag/macos-v1.1.0)

The app has an ad hoc signature. Gatekeeper may block it.

### Windows

<a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.1.0/PulseWatch-Windows-x64-Setup.exe"><img src="docs/download-windows.svg" alt="Download the PulseWatch installer for Windows x64" width="320"></a>
<a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.1.0/PulseWatch-Windows-x64.exe"><img src="docs/download-windows-portable.svg" alt="Download PulseWatch Portable for Windows x64" width="320"></a>

**Windows x64.** Use the installer for a Start menu shortcut, or open the portable EXE directly.

[Direct installer download](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.1.0/PulseWatch-Windows-x64-Setup.exe) · [Direct portable download](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.1.0/PulseWatch-Windows-x64.exe) · [Installer SHA-256](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.1.0/PulseWatch-Windows-x64-Setup.exe.sha256) · [Portable SHA-256](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.1.0/PulseWatch-Windows-x64.exe.sha256) · [Windows release notes](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/tag/windows-v1.1.0)

Both Windows downloads are unsigned. SmartScreen may show a warning. If Windows blocks the file, see the [source build instructions](#build-instructions).

### Linux

<a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads/PulseWatch-x86_64-linux-musl.zip"><img src="docs/download-linux.svg" alt="Download the PulseWatch ZIP for Linux x64" width="320"></a>

[Direct ZIP download](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads/PulseWatch-x86_64-linux-musl.zip) · [SHA-256 list](downloads/SHA256SUMS) · This experimental version uses a local browser dashboard.

## Screenshots

![PulseWatch on Windows with a rolling memory chart and alert threshold](docs/windows.png)

<details>
<summary>Hebrew dashboard · Alert state at a 0% test threshold</summary>

![Right-to-left layout showing a deliberate threshold warning](docs/hebrew.png)

</details>

## Installation and usage

**Windows installer** · Open the setup file, choose English or Hebrew and follow the prompts. Launch PulseWatch from Start. Setup installs for the current user without administrator access. The desktop shortcut is optional. To uninstall, exit PulseWatch and open Windows Settings → Apps → Installed apps → PulseWatch → Uninstall.

**Portable EXE** · Double-click the executable to open the native Windows dashboard. Both Windows builds run without a browser, local server, Python or runtime installer.

**Windows tray** · Click the RAM percentage near the clock to hide or restore the window. If the icon is under **^**, drag it beside the clock to keep it visible. Right-click for pause, resume and exit. Minimize keeps monitoring. Closing with **X** exits. Use **L** to change language, **P** to pause and the arrow keys to adjust the alert threshold.

**Mac menu bar** · Extract the ZIP, then open PulseWatch.app from Finder. Click the RAM reading to open the panel. Click outside to hide it and choose **Quit** inside the panel to exit. The app uses the system appearance. It does not require a browser.

## Features

- View used, available and total memory in GiB, utilization, sample time, OS, data source and uptime.
- Inspect the last 60 samples with rolling minimum, mean and maximum. The graph scales vertically to the readings.
- Set the alert threshold to 0% to test the amber warning, then restore 80%. Equality triggers an alert.
- Pause and resume, switch between English and Hebrew, and exit without leaving a monitoring service. The Linux browser edition stops after 90 seconds of inactivity.

## Architecture

```mermaid
flowchart LR
  OS[Operating system] --> P[platform.c]
  P --> M[memory.c]
  M --> T[Original metric.c threshold]
  T --> W[Windows tray and Win32 dashboard]
  T --> A[Mac menu bar and AppKit panel]
  T --> S[Linux loopback server]
  S -->|JSON| UI[Embedded HTML and Canvas]
  UI -->|Threshold and polling| S
```

## Technology stack and C programming concepts

The C11 core powers three interfaces. Windows uses Win32 and GDI in [desktop.c](src/desktop.c). macOS uses Objective-C and AppKit in [mac.m](src/mac.m). Linux uses a loopback server with embedded HTML and JavaScript. Follow a sample through `collect`, `percentage` and `getStatus`. A caller-owned struct carries byte counts. Validation before unsigned subtraction prevents underflow and rejects a zero denominator. The original enum expresses the threshold decision.

## Supported platforms

The macOS bundle contains both arm64 and x86_64 executables. The Linux ZIP was cross-compiled with Zig 0.14.1. The downloads directory retains the older 1.0 browser builds for reference.

| Target | Data source | Validation |
|---|---|---|
| Windows x64 | GlobalMemoryStatusEx | Local installation, Win32 UI and tray tests |
| macOS arm64 and x86_64 | hw.memsize and Mach VM | Intel CI self-test passed. Apple Silicon binary verified, runtime test pending. Available memory estimates free plus inactive pages |
| Linux | /proc/meminfo | Ubuntu CI passed for source builds. WSL values describe its Linux environment |

## Build instructions

Install CMake 3.20+, Python 3 and a C compiler. Windows was built with MSYS2 UCRT64 GCC and Ninja on PATH. Use Xcode command line tools on macOS or GCC on Linux.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run `build/PulseWatch.exe`, open `build/PulseWatch.app` in Finder or launch `./build/PulseWatch` on Linux with xdg-open. On Linux use `--headless` to print the session URL instead.

### Build the Windows installer

After building the Windows x64 executable in `build/`, run `ISCC.exe installer/PulseWatch.iss` from the repository root using Inno Setup 7 with Hebrew language support. The installer is written to `build/installer/`.

## Testing

CTest runs the original allocation and threshold tests, then a platform-specific integration test. Windows exercises the live window, controls, restore and shutdown. Run `python tests/desktop.py build/PulseWatch.exe --tray` on an interactive Windows desktop with PulseWatch closed. macOS starts the native application in self-test mode. Linux checks real HTTP readings and shutdown.

Run `python tests/downloads.py` with curl to verify the public download links, checksums and ZIP integrity.

## Memory management

The coursework demonstrates calloc, temporary-pointer realloc and free. Each dashboard keeps at most 60 samples. The Windows view releases its drawing resources and replaces the tray icon only when the displayed reading or state changes. The Mac collector releases the Mach host right after each sample.

## Security and privacy

Windows and macOS use native system APIs and start no HTTP server. The Linux browser edition binds to 127.0.0.1 with a random session path. The apps do not send telemetry, store measurement logs, or register for automatic startup.

## Known limitations and roadmap

On Linux, background tabs can throttle polling. The chart uses sample order and excludes pauses. macOS estimates differ from Activity Monitor memory pressure. There is no Developer ID signature or notarization. Next steps include manual macOS validation, signed distribution and evaluating CPU, disk and network counters.

## CI and releases

The workflow is gated by repository variable PULSEWATCH_CI set to enabled after billing review. It builds four targets, runs CTest and retains packages with checksums for one day. For a future release, run the tag workflow on a reviewed v-prefixed tag, verify each archive and platform signature, and attach verified assets to a draft release. Nothing is published automatically.

## License

[MIT](LICENSE) · Copyright 2026 Benjamin Fisher.

## Code signing policy

The Windows installer and portable executable are **unsigned**. PulseWatch has requested help applying for free code signing provided by [SignPath.io](https://signpath.io/), certificate by [SignPath Foundation](https://signpath.org/). No approval or signature is claimed.

- Author, reviewer of external contributions and release approver: [Benjamin-1Fisher](https://github.com/Benjamin-1Fisher).
- Only reviewed source on main may enter the manual Windows signing workflow. Every request requires human approval. Verify the publisher, timestamp, version and tests before replacing a download.
- PulseWatch does not send information to other networked systems. Only the Linux edition uses loopback.

## Development and AI assistance

Benjamin's original console exercise from [b6e083f](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/commit/b6e083ff1bd46c20d43ba2baea83dfff9951bdd4) is preserved under original/. The desktop extension, tests, packaging and documentation were developed with Codex assistance from that commit. The previous cloud archive was unavailable.
