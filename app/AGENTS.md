# app/AGENTS.md

The `tracker` executable — composition root only. The single place where concrete adapter types are mentioned. Read the root `AGENTS.md` first.

## File pointers

- `main.cpp` — ordinary `main`. Builds the dependency graph, then constructs `MainWindow` after the services so the window is destroyed first.
- `CMakeLists.txt` — declares the `tracker` target. Sets `WIN32_EXECUTABLE TRUE` on Windows. Links `tracker_core`, `tracker_ui`, and `Qt6::Widgets`. Does **not** link `tracker_warnings`. On Windows it links `Qt6::EntryPoint` when that target exists, copies the MinGW runtime DLLs, and runs `windeployqt --no-translations`.

## Conventions

1. **Composition root is the only place** that names concrete adapters: `StdFileSystem`, `SqliteDatabase`, `SqliteGameTitleRepository`, `SqliteFormatRepository`, `SqliteRotationRepository`, `SqliteDeckRepository`, `SqliteGameTypeRepository`, `SqliteGameRepository`, `ConfigService`, `DataDirectoryService`, `GameTitleService`, `FormatService`, `DeckService`, `GameTypeService`, `GameService`, `GameImportService`. If a concrete adapter type appears anywhere else in the codebase, move the wiring here.
2. **Declare services before the window.** Locals are destroyed in reverse order, so the window must be declared after the service graph.
3. **`config.json` location** is the executable's parent directory, resolved via `QCoreApplication::applicationFilePath()`. Do not change this.
4. Set the Fusion style before any window is shown.

## Required follow-ups

- After adding a new core service you **must** construct it here and add a reference field to `AppContext`.

## Anti-patterns

- Don't add business logic here. If something is more than constructing a service, it belongs in `core/`.
- Don't hold a parented widget in a `unique_ptr`. Qt owns children.

## Commands

- Build the binary: `cmake --build build --target tracker`
- Run on Windows: `.\build\bin\tcg-game-tracker.exe`
