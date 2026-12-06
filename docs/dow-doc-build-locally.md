# Build Locally Guide

This guide explains how to build TCG Game Tracker on Windows and Linux, how dependencies are resolved, and how to run tests locally.

## Build Model

The project uses CMake and builds one desktop executable:

- executable target: `tracker` (output binary: `tcg-game-tracker` / `tcg-game-tracker.exe`)
- language standard: C++20
- layered targets: `tracker_core` (logic), `tracker_ui` (Qt UI), `tracker` (composition root)

## Dependency Model

Dependencies are managed with CMake `FetchContent` in `cmake/Dependencies.cmake`.

Pinned versions:

- `nlohmann/json` `v3.11.3`
- `miniz` `3.0.2` (ZIP inflate/deflate for XLSX import and export)
- `SQLite` `3.53.4` (amalgamation — `sqlite3.c` compiled as a static lib)
- `Qt` 6.5+ Widgets and Svg, found with `find_package` (not fetched)
- `doctest` `v2.4.11` (only when tests are enabled)

On first configure, CMake downloads sources. Later builds reuse cached dependencies under `build/_deps`. Qt itself is an installed shared library.

## Qt

The desktop app is built only when `TRACKER_BUILD_APP` is ON (the default). Install Qt 6.5 or newer with the Widgets and Svg components. On Windows MSYS2 UCRT64 that is `mingw-w64-ucrt-x86_64-qt6-base` and `mingw-w64-ucrt-x86_64-qt6-svg`. Ubuntu 24.04 apt ships Qt 6.4, which is too old; CI installs Qt 6.8. Pass `-DTRACKER_BUILD_APP=OFF` to configure tests without Qt.

## Prerequisites

### Windows

Recommended: Clang + Ninja

- LLVM/Clang 14+ on `PATH`
- CMake 3.22+
- Ninja on `PATH`

Verified fallback: MSYS2 UCRT64 + MinGW-w64 GCC

- MSYS2 UCRT64 toolchain (`gcc`, `cmake`, `make` or `ninja`)
- CMake 3.22+

MSVC is intentionally not supported.

### Linux

- GCC 11+ or Clang 14+
- CMake 3.22+
- Ninja (recommended)
- Qt 6.5+ with Widgets and Svg. Ubuntu 24.04 apt is 6.4 and is too old; install a newer kit and export `CMAKE_PREFIX_PATH`.

## Configure And Build

### Clang + Ninja (any OS)

```bash
cmake -S . -B build -G Ninja
cmake --build build --parallel
```

### MinGW-w64 (Windows MSYS2)

```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Run The App

```bash
./build/bin/tcg-game-tracker
```

On Windows: `.\build\bin\tcg-game-tracker.exe`

## Run Tests

```bash
ctest --test-dir build --output-on-failure
```

Tests are enabled by default (`TRACKER_BUILD_TESTS=ON`).

## CMake Options

| Option | Default | Purpose |
|---|---|---|
| `TRACKER_BUILD_APP` | `ON` | Build the Qt Widgets desktop app |
| `TRACKER_BUILD_TESTS` | `ON` | Build unit test suite |
| `TRACKER_APP_VERSION` | `${PROJECT_VERSION} (localbuild)` | Embedded version string |

## Troubleshooting

- **Permission denied linking on Windows**: close the running app before rebuilding.
- **Missing DLLs on Windows**: the build copies the MinGW runtime and runs `windeployqt`. The first launch after a fresh build can be slow while Defender scans the new DLLs.
- **Qt not found**: install the MSYS2 Qt packages named in the fatal configure error, or pass `-DTRACKER_BUILD_APP=OFF`.
