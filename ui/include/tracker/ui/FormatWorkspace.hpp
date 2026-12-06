#pragma once

#include "tracker/domain/DeckStatistics.hpp"

#include <QWidget>

#include <cstdint>
#include <vector>

class QTabWidget;

namespace tracker::ui {

struct AppContext;
class DecksPanel;
class DeckStatisticsPanel;
class GamesPanel;
class StatisticsPanel;

class FormatWorkspace : public QWidget {
public:
    FormatWorkspace(QWidget* parent, AppContext& ctx);

    void loadFormat(std::int64_t formatId, std::int64_t rotationId = 0);
    void applyTheme();

private:
    void openDeckStats(const DeckStatsKey& key);
    void closeDeckTab(int index);
    void closeAllDeckTabs();
    void hideFixedCloseButtons();
    void onTabChanged(int index);

    AppContext& ctx_;
    std::int64_t formatId_{0};
    std::int64_t rotationId_{0};
    QTabWidget* tabs_{nullptr};
    GamesPanel* games_{nullptr};
    StatisticsPanel* statistics_{nullptr};
    DecksPanel* decks_{nullptr};
    std::vector<DeckStatsKey> deckKeys_;
    std::vector<DeckStatisticsPanel*> deckPanels_;
};

}  // namespace tracker::ui
