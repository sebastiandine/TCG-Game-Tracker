#pragma once

#include "tracker/domain/DeckStatistics.hpp"
#include "tracker/domain/Enums.hpp"

#include <QFrame>
#include <QLabel>
#include <QString>
#include <array>
#include <vector>

class QHBoxLayout;

namespace tracker::ui {

struct StatCard {
    QFrame* panel{nullptr};
    QLabel* caption{nullptr};
    QLabel* value{nullptr};
};

struct RankedRow {
    QWidget* row{nullptr};
    QLabel*  rank{nullptr};
    QLabel*  name{nullptr};
    QLabel*  record{nullptr};
    QLabel*  pct{nullptr};
};

struct RankedList {
    QFrame*                  panel{nullptr};
    QLabel*                  heading{nullptr};
    QLabel*                  emptyLabel{nullptr};
    std::array<RankedRow, 5> rows{};
};

[[nodiscard]] QString winPctLabel(const MatchRecord& rec);

void buildStatCard(QWidget* parent, StatCard& card, const char* caption);
void setStatCardValue(StatCard& card, const QString& value);
void paintStatCard(StatCard& card, const QColor& valueColour, Theme theme);

void buildRankedList(QWidget* parent, RankedList& list, const char* heading,
                     const char* emptyText);
void fillRankedList(RankedList& list, const std::vector<MatchupStats>& data);
void paintRankedList(RankedList& list, const QColor& pctColour, Theme theme);

void addDashboardItems(QHBoxLayout* row, std::initializer_list<QWidget*> items);

}  // namespace tracker::ui
