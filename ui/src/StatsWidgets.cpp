#include "tracker/ui/StatsWidgets.hpp"

#include "tracker/ui/Theme.hpp"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace tracker::ui {
namespace {

constexpr int kRankedCount = 5;

void paintSurface(QWidget* widget, const QColor& bg, const QColor& fg) {
    if (widget == nullptr) return;
    widget->setAutoFillBackground(true);
    QPalette palette = widget->palette();
    palette.setColor(QPalette::Window, bg);
    palette.setColor(QPalette::WindowText, fg);
    widget->setPalette(palette);
}

}  // namespace

QString winPctLabel(const MatchRecord& rec) {
    const auto pct = rec.winPercentage();
    if (!pct) return QString::fromUtf8("\xE2\x80\x94");
    return QString::number(*pct, 'f', 1) + QStringLiteral("%");
}

void buildStatCard(QWidget* parent, StatCard& card, const char* caption) {
    card.panel = new QFrame(parent);
    card.panel->setFrameShape(QFrame::StyledPanel);
    card.panel->setMinimumWidth(128);
    card.panel->setMaximumWidth(168);
    auto* sizer = new QVBoxLayout(card.panel);
    sizer->setContentsMargins(10, 10, 10, 10);
    card.caption = new QLabel(QString::fromUtf8(caption), card.panel);
    card.value = new QLabel(QStringLiteral("0"), card.panel);
    QFont valueFont = card.value->font();
    valueFont.setBold(true);
    valueFont.setPointSize(valueFont.pointSize() + 6);
    card.value->setFont(valueFont);
    sizer->addWidget(card.caption);
    sizer->addWidget(card.value);
}

void setStatCardValue(StatCard& card, const QString& value) {
    if (card.value != nullptr) card.value->setText(value);
}

void paintStatCard(StatCard& card, const QColor& valueColour, Theme theme) {
    if (card.panel == nullptr) return;
    const QColor fill = dashboardCardFill(theme);
    paintSurface(card.panel, fill, QApplication::palette().color(QPalette::WindowText));
    paintSurface(card.caption, fill, dashboardMuted(theme));
    paintSurface(card.value, fill, valueColour);
}

void buildRankedList(QWidget* parent, RankedList& list, const char* heading,
                     const char* emptyText) {
    list.panel = new QFrame(parent);
    list.panel->setFrameShape(QFrame::StyledPanel);
    list.panel->setMinimumWidth(260);
    list.panel->setMaximumWidth(380);
    list.panel->setMinimumHeight(168);
    auto* sizer = new QVBoxLayout(list.panel);
    sizer->setContentsMargins(10, 10, 10, 8);
    list.heading = new QLabel(QString::fromUtf8(heading), list.panel);
    QFont headingFont = list.heading->font();
    headingFont.setBold(true);
    list.heading->setFont(headingFont);
    sizer->addWidget(list.heading);
    list.emptyLabel = new QLabel(QString::fromUtf8(emptyText), list.panel);
    sizer->addWidget(list.emptyLabel);
    for (int i = 0; i < kRankedCount; ++i) {
        auto& row = list.rows[static_cast<std::size_t>(i)];
        row.row = new QWidget(list.panel);
        auto* hs = new QHBoxLayout(row.row);
        hs->setContentsMargins(0, 0, 0, 0);
        row.rank = new QLabel(QString::number(i + 1) + QStringLiteral("."), row.row);
        QFont rankFont = row.rank->font();
        rankFont.setBold(true);
        row.rank->setFont(rankFont);
        row.name = new QLabel(row.row);
        row.record = new QLabel(row.row);
        row.pct = new QLabel(row.row);
        QFont pctFont = row.pct->font();
        pctFont.setBold(true);
        row.pct->setFont(pctFont);
        hs->addWidget(row.rank);
        hs->addWidget(row.name, 1);
        hs->addWidget(row.record);
        hs->addWidget(row.pct);
        sizer->addWidget(row.row);
        row.row->hide();
    }
}

void addDashboardItems(QHBoxLayout* row, std::initializer_list<QWidget*> items) {
    if (row == nullptr) return;
    bool first = true;
    for (QWidget* item : items) {
        if (item == nullptr) continue;
        if (!first) row->addSpacing(8);
        first = false;
        row->addWidget(item);
    }
    row->addStretch(1);
}

void fillRankedList(RankedList& list, const std::vector<MatchupStats>& data) {
    const bool empty = data.empty();
    if (list.emptyLabel != nullptr) list.emptyLabel->setVisible(empty);
    for (int i = 0; i < kRankedCount; ++i) {
        auto& row = list.rows[static_cast<std::size_t>(i)];
        if (row.row == nullptr) continue;
        if (static_cast<std::size_t>(i) >= data.size()) {
            row.row->hide();
            continue;
        }
        const auto& item = data[static_cast<std::size_t>(i)];
        row.rank->setText(QString::number(i + 1) + QStringLiteral("."));
        row.name->setText(QString::fromUtf8(item.label.c_str()));
        row.record->setText(QStringLiteral("%1W %2L %3D")
                                .arg(item.record.wins)
                                .arg(item.record.losses)
                                .arg(item.record.draws));
        row.pct->setText(winPctLabel(item.record));
        row.row->show();
    }
}

void paintRankedList(RankedList& list, const QColor& pctColour, Theme theme) {
    if (list.panel == nullptr) return;
    const QColor fill = dashboardCardFill(theme);
    const QColor muted = dashboardMuted(theme);
    const QColor text = QApplication::palette().color(QPalette::WindowText);
    paintSurface(list.panel, fill, text);
    paintSurface(list.heading, fill, text);
    paintSurface(list.emptyLabel, fill, muted);
    for (auto& row : list.rows) {
        paintSurface(row.row, fill, text);
        paintSurface(row.rank, fill, muted);
        paintSurface(row.name, fill, text);
        paintSurface(row.record, fill, muted);
        paintSurface(row.pct, fill, pctColour);
    }
}

}  // namespace tracker::ui
