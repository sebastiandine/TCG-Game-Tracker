# ui/AGENTS.md

`tracker_ui` static library — Qt Widgets adapter. The **only** target that may include Qt headers. Read the root `AGENTS.md` first.

## Layer pointers

- `include/tracker/ui/AppContext.hpp` — the boundary type. A struct of references to shared core services. UI code talks to core only through this struct, never by including a concrete adapter header.
- `include/tracker/ui/MainWindow.hpp` + `src/MainWindow.cpp` — top-level window. File / Games / Formats / Data / Help are a `QMenuBar`. When no format is selected a centered label is shown; when a format is selected a `FormatWorkspace` replaces it.
- `include/tracker/ui/FormatWorkspace.hpp` — `QTabWidget` with Games, Statistics, and Decks, plus closeable per-deck statistics tabs. Those tabs are modes inside one format.
- `include/tracker/ui/Theme.hpp` + `src/Theme.cpp` — Fusion palettes and `QStyleHints::setColorScheme`. The add-button SVG is re-rasterized when the palette changes.
- `include/tracker/ui/AppVersion.hpp.in` — `kAppVersion` from `TRACKER_APP_VERSION`.

## Conventions

1. **Only consume core through `AppContext`.** Do not include any header from `tracker/infra/` here.
2. **Ownership**: widgets are parented. Do **not** also hold them in a `unique_ptr`.
3. **No `tracker_warnings`.** Qt headers trip `-Wpedantic` / `-Wshadow`.
4. **UTF-8**: domain strings are `std::string`. Display with `QString::fromUtf8`. Write back with `toUtf8`.
5. **No widget calls off the GUI thread.**
6. Every header that contains `Q_OBJECT` is listed in `CMakeLists.txt`.
7. After a theme change, rebuild and run `tracker`, not only `tracker_ui`.

## Required follow-ups

- After adding a new `.cpp` you **must** add it to `ui/CMakeLists.txt`.
- After changing `AppContext` you **must** update `app/main.cpp`.

## Commands

Build the UI library: `cmake --build build --target tracker_ui`
