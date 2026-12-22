# PulseWatch

**A live RAM monitor in C11** · Windows x64 · Experimental builds for macOS and Linux

[Downloads](#downloads) · [Build from source](#build-instructions) · [Architecture](#architecture) · [Tests](#testing) · [MIT license](LICENSE)

PulseWatch reads physical memory once per second and draws the last minute of usage in your browser. The executable serves the dashboard over a local socket and includes the web assets, so the monitor runs without a separate web server.

![PulseWatch on Windows with a rolling memory chart and alert threshold](docs/windows.png)

<details>
<summary>Hebrew dashboard · Alert state at a 0% test threshold</summary>

![Right-to-left layout showing a deliberate threshold warning](docs/hebrew.png)

</details>

## Downloads

<p align="center">
  <a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.0.0/PulseWatch-Windows-x64-Setup.exe"><img src="docs/download-windows.svg" alt="Download PulseWatch installer for Windows x64" width="320"></a>
</p>
<p align="center">
  <a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads/PulseWatch-Windows-x64.exe">Portable EXE</a> · <a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/download/windows-v1.0.0/PulseWatch-Windows-x64-Setup.exe.sha256">Installer SHA-256</a> · <a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/releases/tag/windows-v1.0.0">Release notes</a>
</p>

Both Windows downloads are unsigned. SmartScreen may display a warning. If Windows blocks the file, stop and see the [source build instructions](#build-instructions).

<p align="center"><strong>Experimental builds</strong> · Native testing pending</p>
<p align="center">
  <a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads/PulseWatch-aarch64-macos.zip"><img src="docs/download-apple.svg" alt="Download macOS · Apple Silicon  ·  ZIP" width="212"></a>
  <a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads/PulseWatch-x86_64-macos.zip"><img src="docs/download-intel.svg" alt="Download macOS · Intel  ·  ZIP" width="212"></a>
  <a href="https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads/PulseWatch-x86_64-linux-musl.zip"><img src="docs/download-linux.svg" alt="Download Linux · x64  ·  ZIP" width="212"></a>
</p>

The Mac apps are not notarized.

[Portable and ZIP checksums](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/blob/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads/SHA256SUMS) · [Browse portable builds](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/tree/fb0f076e4dafc82378bef0b71e65b217c4afd0f2/downloads) · [Original C coursework](original/)

The installer includes the application, an icon, the MIT license and an uninstaller. The portable download runs without installation.

## Installation and usage

**Windows installer** · Open the setup file, choose English or Hebrew and follow the prompts. Launch PulseWatch from Start. Setup installs for the current user without administrator access. The desktop shortcut is optional. To uninstall, exit PulseWatch and open Windows Settings → Apps → Installed apps → PulseWatch → Uninstall.

**Portable EXE** · Double-click the standalone executable. Both versions open the same dashboard in your default browser and require no Python or compiler at runtime.

## Features

- View used, available and total memory in GiB, utilization, sample time, OS, data source and uptime.
- Inspect the last 60 samples with rolling minimum, mean and maximum. The graph scales vertically to the readings.
- Set the alert threshold to 0% to test the amber warning, then restore 80%. Equality triggers an alert.
- Pause, resume, switch between English and Hebrew, or select **Exit** to stop the local process immediately. Closing the tab alone leaves a 90-second inactivity timeout.

## Architecture

```mermaid
flowchart LR
  OS[Operating system] --> P[platform.c]
  P --> M[memory.c]
  M --> T[Original metric.c threshold]
  T --> S[server.c on loopback]
  S -->|JSON| UI[Embedded HTML and Canvas]
  UI -->|Threshold and polling| S
```

## Technology stack and C programming concepts

C11, OS APIs, TCP sockets, CMake, HTML, CSS and vanilla JavaScript. Python embeds the page at build time. Follow a request from `handle` to `collect`, then `percentage` and `getStatus`. A caller-owned struct carries byte counts. Validation before unsigned subtraction prevents underflow and rejects a zero denominator. The original enum expresses the threshold decision.

## Supported platforms

The macOS and Linux packages were cross-compiled on Windows with Zig 0.14.1. Archive and CPU architecture checks passed. Native testing is pending.

| Target | Data source | Validation |
|---|---|---|
| Windows x64 | GlobalMemoryStatusEx | Local build, integration and browser tests |
| macOS arm64 and x86_64 | hw.memsize and Mach VM | Native testing pending. Available memory estimates free plus inactive pages |
| Linux | /proc/meminfo | Native testing pending. WSL values describe its Linux environment |

## Build instructions

Install CMake 3.20+, Python 3 and a C compiler. Windows was built with MSYS2 UCRT64 GCC and Ninja on PATH. Use Xcode command line tools on macOS or GCC on Linux.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run `build/PulseWatch.exe`, open `build/PulseWatch.app` in Finder or launch `./build/PulseWatch` on Linux with xdg-open. Use `--headless` to print the session URL instead.

### Build the Windows installer

After building the Windows x64 executable in `build/`, run `ISCC.exe installer/PulseWatch.iss` from the repository root using Inno Setup 7 with Hebrew language support. The installer is written to `build/installer/`.

## Testing

CTest exercises the original allocation helpers, boundary cases, real measurements, rejection of invalid requests and shutdown. For browser regression tests install Python Playwright and Chrome, then run `python tests/browser.py build/PulseWatch.exe` from the repository root. It refreshes both screenshots.

## Memory management

The coursework demonstrates calloc, temporary-pointer realloc and free. The monitor uses fixed-size request and response buffers, closes accepted sockets and releases Mach host rights. Browser history is bounded. A Windows probe saw 94 handles throughout 3,001 requests and stable private bytes from request 500 onward. This is a smoke test, not a leak proof.

## Security and privacy

The server binds to 127.0.0.1 on an ephemeral port, checks the Host header and uses a random session path. Keep the URL private. There are no external page assets, telemetry, persistent measurement logs, startup entries or remote commands. Browser history may retain the local URL.

## Known limitations and roadmap

Background tabs can throttle polling. The chart uses sample order and excludes pauses. macOS estimates differ from Activity Monitor memory pressure. There is no Developer ID signature or notarization. Next steps include native Mac and Linux validation, signed distribution and evaluating CPU, disk and network counters.

## CI and releases

The workflow is gated by repository variable PULSEWATCH_CI set to enabled after billing review. It builds four targets, runs CTest and retains packages with checksums for one day. For a future release, run the tag workflow on a reviewed v-prefixed tag, verify each archive and platform signature, and attach verified assets to a draft release. Nothing is published automatically.

## License

[MIT](LICENSE) · Copyright 2026 Benjamin Fisher.

## Code signing policy

The Windows installer and portable executable are **unsigned**. PulseWatch has requested help applying for free code signing provided by [SignPath.io](https://signpath.io/), certificate by [SignPath Foundation](https://signpath.org/). No approval or signature is claimed.

- Author, reviewer of external contributions and release approver: [Benjamin-1Fisher](https://github.com/Benjamin-1Fisher).
- Only reviewed source on main may enter the manual Windows signing workflow. Every request requires human approval. Verify the publisher, timestamp, version and tests before replacing a download.
- PulseWatch does not send information to other networked systems. The dashboard communicates locally over loopback.

## Development and AI assistance

Benjamin's original console exercise from [b6e083f](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/commit/b6e083ff1bd46c20d43ba2baea83dfff9951bdd4) is preserved under original/. The desktop extension, tests, packaging and documentation were developed with Codex assistance from that commit. The previous cloud archive was unavailable.
