#pragma once

#include "tracker/domain/Format.hpp"
#include "tracker/domain/GameTitle.hpp"

#include <QMainWindow>

#include <cstdint>
#include <string>
#include <vector>

class QLabel;
class QMenu;
class QStackedWidget;

namespace tracker::ui {

struct AppContext;
class FormatWorkspace;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(AppContext& ctx);

private:
    void buildMenus();
    void applyTheme();
    bool rebuildGamesMenu();
    bool rebuildFormatsMenu();
    void restoreSelection();
    void selectGame(std::int64_t gameId);
    void selectFormat(std::int64_t formatId, std::int64_t rotationId);
    void persistSelection();
    void updateTitleAndEmptyState();
    void promptExpiredRotation();
    void openNewRotation(std::int64_t formatId);
    void openEditRotation(std::int64_t formatId, std::int64_t rotationId);

    void onSettings();
    void onAbout();
    void onCreateGame();
    void onCreateFormat();
    void onCreateGameType();
    void onCreateArchetype();
    void onImportGames();
    void onExportGames();

    AppContext& ctx_;
    QMenu* gamesMenu_{nullptr};
    QMenu* formatsMenu_{nullptr};
    QStackedWidget* stack_{nullptr};
    QLabel* emptyLabel_{nullptr};
    FormatWorkspace* workspace_{nullptr};

    std::vector<GameTitle> loadedGames_;
    std::vector<Format> loadedFormats_;
    struct FormatMenuEntry {
        std::int64_t formatId{0};
        std::int64_t rotationId{0};
        bool newRotation{false};
        bool editRotation{false};
    };
    std::vector<FormatMenuEntry> formatMenuEntries_;
    std::int64_t selectedGameId_{0};
    std::int64_t selectedFormatId_{0};
    std::int64_t selectedRotationId_{0};
    std::string selectedRotationName_;
};

}  // namespace tracker::ui
