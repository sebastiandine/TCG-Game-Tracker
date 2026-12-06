#pragma once

#include "tracker/domain/Deck.hpp"
#include "tracker/domain/Game.hpp"
#include "tracker/domain/GameType.hpp"

#include <QWidget>

#include <cstdint>
#include <string>
#include <vector>

class QLineEdit;
class QPushButton;
class QTableWidget;

namespace tracker::ui {

struct AppContext;

class GamesPanel : public QWidget {
public:
    GamesPanel(QWidget* parent, AppContext& ctx);

    void loadFormat(std::int64_t formatId, std::int64_t rotationId = 0);
    void applyTheme();

private:
    void onAdd();
    void onEditRow(int row);
    void onColumnClick(int column);
    void refreshList();
    void rebuildRows();
    [[nodiscard]] QString cellText(const Game& game, int column) const;
    [[nodiscard]] bool matchesFilter(const Game& game) const;

    AppContext& ctx_;
    std::int64_t formatId_{0};
    std::int64_t rotationId_{0};
    std::int64_t lastDeckId_{0};
    std::int64_t lastGameTypeId_{0};

    std::vector<Game> allGames_;
    std::vector<const Game*> visible_;
    std::vector<Deck> decks_;
    std::vector<GameType> gameTypes_;

    int sortCol_{-1};
    bool sortAsc_{false};
    std::string filter_;
    bool rebuilding_{false};

    QPushButton* addButton_{nullptr};
    QLineEdit* filterInput_{nullptr};
    QTableWidget* table_{nullptr};
};

}  // namespace tracker::ui
