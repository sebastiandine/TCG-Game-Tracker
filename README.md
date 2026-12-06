# TCG Game Tracker

TCG Game Tracker is a desktop application for tracking trading-card-game results and statistics across multiple games and formats. Built with C++20 and Qt 6 Widgets.

## Technical Overview

This is a C++20 project with a Qt Widgets UI:

- `core/`: domain logic, services, and infrastructure adapters
- `ui/`: Qt Widgets presentation layer
- `app/`: executable composition root

Key libraries used by the project:

- `nlohmann/json`: JSON serialization/deserialization
- `miniz`: ZIP inflate/deflate for XLSX import and export
- `doctest`: unit testing

For contributor documentation, see the [`docs/`](docs/README.md) directory.

## Quick Start

### Prerequisites

- CMake 3.22+
- Clang 14+ (preferred) or MinGW-w64 GCC 11+
- Ninja (recommended) or Make

### Build

```bash
cmake -S . -B build -G Ninja
cmake --build build --parallel
```

### Run

```bash
./build/bin/tcg-game-tracker
```

On Windows: `.\build\bin\tcg-game-tracker.exe`

### Test

```bash
ctest --test-dir build --output-on-failure
```

Qt 6.5+ Widgets and Svg must be installed (MSYS2: `mingw-w64-ucrt-x86_64-qt6-base` and `mingw-w64-ucrt-x86_64-qt6-svg`). Pass `-DTRACKER_BUILD_APP=OFF` to configure the core tests without Qt.

## License

MIT — see [LICENSE](LICENSE).
