#pragma once

#include "tracker/domain/DeckStatistics.hpp"
#include "tracker/ui/StatsWidgets.hpp"

#include <QWidget>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class QLabel;
class QLineEdit;
class QTreeWidget;
class QTreeWidgetItem;

namespace tracker::ui {

struct AppContext;

class StatisticsPanel : public QWidget {
public:
    StatisticsPanel(QWidget* parent, AppContext& ctx,
                    std::function<void(const DeckStatsKey&)> onOpenDeckStats);

    void loadFormat(std::int64_t formatId, std::int64_t rotationId = 0);
    void applyTheme();

private:
    void refresh();
    void rebuildTree();
    void openSelected(QTreeWidgetItem* item);

    AppContext& ctx_;
    std::function<void(const DeckStatsKey&)> onOpen_;
    std::int64_t formatId_{0};
    std::int64_t rotationId_{0};
    std::string filter_;
    bool rebuilding_{false};
    std::vector<DeckNameStats> rows_;
    FormatStatistics formatStats_{};

    QLabel* title_{nullptr};
    StatCard gamesCard_{};
    StatCard winsCard_{};
    StatCard lossesCard_{};
    StatCard drawsCard_{};
    StatCard winPctCard_{};
    StatCard decksCard_{};
    StatCard opponentsCard_{};
    StatCard streakCard_{};
    RankedList best_{};
    RankedList worst_{};
    RankedList mostPlayed_{};
    QLineEdit* filterInput_{nullptr};
    QTreeWidget* tree_{nullptr};
};

}  // namespace tracker::ui
