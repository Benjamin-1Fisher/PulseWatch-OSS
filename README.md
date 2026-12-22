# PulseWatch

**[Download PulseWatch for Windows x64](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/refs/heads/codex/pulsewatch-desktop/downloads/PulseWatch-Windows-x64.exe)** · [SHA-256](downloads/SHA256SUMS) · [Original C coursework](original/)

Experimental cross-builds from Windows with Zig 0.14.1, checked for archive integrity and architecture only. No native runtime verification or notarization.

[Apple Silicon](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/refs/heads/codex/pulsewatch-desktop/downloads/PulseWatch-aarch64-macos.zip) · [Intel Mac](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/refs/heads/codex/pulsewatch-desktop/downloads/PulseWatch-x86_64-macos.zip) · [Linux x64](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/raw/refs/heads/codex/pulsewatch-desktop/downloads/PulseWatch-x86_64-linux-musl.zip)

## Project overview

PulseWatch reads physical memory from the operating system and displays it in a browser dashboard served by the same executable. The Windows build was tested locally on x64. Sign in to GitHub with access to this private repository to download it.

## Installation and usage

Double-click the Windows executable. It opens your default browser. No Python, compiler, installation or administrator account is required for normal use. This build is unsigned. Respect SmartScreen warnings and use the source build instructions below if the downloaded file is blocked.

## Features

- View used, available and total memory in GiB, utilization, sample time, OS, data source and uptime.
- Inspect the last 60 samples with rolling minimum, mean and maximum. The graph scales vertically to the readings.
- Set the alert threshold to 0% to test the amber warning, then restore 80%. Equality triggers an alert.
- Pause, resume, switch between English and Hebrew, or select **Exit** to stop the local process immediately. Closing the tab alone leaves a 90-second inactivity timeout.

## Screenshots

Live Windows readings during a Chrome test. The Hebrew view shows a deliberate 0% threshold.

![Windows memory overview](docs/windows.png)
![Hebrew warning state](docs/hebrew.png)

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

## Testing

CTest exercises the original allocation helpers, boundary cases, real measurements, rejection of invalid requests and shutdown. For browser regression tests install Python Playwright and Chrome, then run `python tests/browser.py build/PulseWatch.exe` from the repository root. It refreshes both screenshots.

## Memory management

The coursework demonstrates calloc, temporary-pointer realloc and free. The monitor uses fixed-size request and response buffers, closes accepted sockets and releases Mach host rights. Browser history is bounded. A Windows probe saw 94 handles throughout 3,001 requests and stable private bytes from request 500 onward. This is a smoke test, not a leak proof.

## Security and privacy

The server binds to 127.0.0.1 on an ephemeral port, checks the Host header and uses a random session path. Keep the URL private. There are no external page assets, telemetry, persistent measurement logs, startup entries or remote commands. Browser history may retain the local URL.

## Known limitations and roadmap

Background tabs can throttle polling. The chart uses sample order and excludes pauses. macOS estimates differ from Activity Monitor memory pressure. There is no Developer ID signature or notarization. Next steps include native Mac and Linux validation, signed distribution and evaluating CPU, disk and network counters.

## CI and releases

The workflow is gated by repository variable PULSEWATCH_CI set to enabled after billing review. It builds four targets, runs CTest and retains packages with checksums for one day. For a future release, run the tag workflow on a reviewed v-prefixed tag, verify each archive and platform signature, and attach verified assets to a private draft release. Nothing is published automatically.

## Development and AI assistance

Benjamin's original console exercise from [b6e083f](https://github.com/Benjamin-1Fisher/PulseWatch-OSS/commit/b6e083ff1bd46c20d43ba2baea83dfff9951bdd4) is preserved under original/. The desktop extension, tests, packaging and documentation were developed with Codex assistance from that commit. The previous cloud archive was unavailable.
