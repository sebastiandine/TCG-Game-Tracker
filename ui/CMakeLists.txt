set(CMAKE_AUTOMOC ON)

add_library(tracker_ui STATIC
    include/tracker/ui/MainWindow.hpp
    src/Theme.cpp
    src/RotationFields.cpp
    src/StatsWidgets.cpp
    src/DeckDelete.cpp
    src/SettingsDialog.cpp
    src/CreateGameTitleDialog.cpp
    src/CreateArchetypeDialog.cpp
    src/CreateGameTypeDialog.cpp
    src/CreateFormatDialog.cpp
    src/CreateRotationDialog.cpp
    src/RenameDeckDialog.cpp
    src/EditDeckDialog.cpp
    src/GameDialog.cpp
    src/GamesPanel.cpp
    src/DecksPanel.cpp
    src/StatisticsPanel.cpp
    src/DeckStatisticsPanel.cpp
    src/ImportGamesDialog.cpp
    src/ExportGamesDialog.cpp
    src/FormatWorkspace.cpp
    src/MainWindow.cpp
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/tracker/ui/AppVersion.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/tracker/ui/AppVersion.hpp
    @ONLY
)

target_include_directories(tracker_ui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
)

target_link_libraries(tracker_ui
    PUBLIC
        tracker_core
        Qt6::Widgets
        Qt6::Svg
)

target_compile_features(tracker_ui PUBLIC cxx_std_20)
