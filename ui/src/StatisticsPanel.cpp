#include "tracker/ui/StatisticsPanel.hpp"

#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/StatsWidgets.hpp"
#include "tracker/ui/Theme.hpp"
#include "tracker/ui/UiText.hpp"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace tracker::ui {
namespace {

constexpr int kScopeRole = Qt::UserRole;
constexpr int kNameRole = Qt::UserRole + 1;
constexpr int kVariantIdRole = Qt::UserRole + 2;
constexpr int kVariantRole = Qt::UserRole + 3;

void setRecord(QTreeWidgetItem* item, const MatchRecord& rec) {
    item->setText(1, QString::number(rec.total()));
    item->setText(2, QString::number(rec.wins));
    item->setText(3, QString::number(rec.losses));
    item->setText(4, QString::number(rec.draws));
    item->setText(5, winPctLabel(rec));
    item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
    item->setTextAlignment(2, Qt::AlignRight | Qt::AlignVCenter);
    item->setTextAlignment(3, Qt::AlignRight | Qt::AlignVCenter);
    item->setTextAlignment(4, Qt::AlignRight | Qt::AlignVCenter);
    item->setTextAlignment(5, Qt::AlignRight | Qt::AlignVCenter);
}

QString streakLabel(int streak) {
    if (streak > 0) return QStringLiteral("%1W").arg(streak);
    if (streak < 0) return QStringLiteral("%1L").arg(-streak);
    return QString::fromUtf8("\xE2\x80\x94");
}

bool rowMatches(const DeckNameStats& row, const std::string& filter) {
    if (containsCI(row.name, filter)) return true;
    for (const auto& variant : row.variants) {
        if (containsCI(variant.deck.name, filter) || containsCI(variant.deck.variant, filter)) {
            return true;
        }
    }
    return false;
}

}  // namespace

StatisticsPanel::StatisticsPanel(QWidget* parent, AppContext& ctx,
                                 std::function<void(const DeckStatsKey&)> onOpenDeckStats)
    : QWidget(parent), ctx_(ctx), onOpen_(std::move(onOpenDeckStats)) {
    auto* root = new QVBoxLayout(this);
    title_ = new QLabel(QStringLiteral("Statistics"), this);
    QFont titleFont = title_->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    title_->setFont(titleFont);
    root->addWidget(title_);

    auto* kpi = new QHBoxLayout;
    buildStatCard(this, gamesCard_, "Games");
    buildStatCard(this, winsCard_, "Wins");
    buildStatCard(this, lossesCard_, "Losses");
    buildStatCard(this, drawsCard_, "Draws");
    buildStatCard(this, winPctCard_, "Win %");
    addDashboardItems(kpi, {gamesCard_.panel, winsCard_.panel, lossesCard_.panel, drawsCard_.panel,
                            winPctCard_.panel});
    root->addLayout(kpi);

    auto* extra = new QHBoxLayout;
    buildStatCard(this, decksCard_, "Decks");
    buildStatCard(this, opponentsCard_, "Opponents");
    buildStatCard(this, streakCard_, "Streak");
    addDashboardItems(extra, {decksCard_.panel, opponentsCard_.panel, streakCard_.panel});
    root->addLayout(extra);

    auto* highlights = new QHBoxLayout;
    buildRankedList(this, best_, "Best decks", "No decks yet");
    buildRankedList(this, worst_, "Worst decks", "No decks yet");
    buildRankedList(this, mostPlayed_, "Most played", "No decks yet");
    addDashboardItems(highlights, {best_.panel, worst_.panel, mostPlayed_.panel});
    root->addLayout(highlights);

    auto* toolbar = new QHBoxLayout;
    auto* heading = new QLabel(QStringLiteral("Deck records"), this);
    QFont headingFont = heading->font();
    headingFont.setBold(true);
    heading->setFont(headingFont);
    filterInput_ = new QLineEdit(this);
    filterInput_->setPlaceholderText(QStringLiteral("Filter decks..."));
    filterInput_->setFixedWidth(220);
    toolbar->addWidget(heading);
    toolbar->addStretch(1);
    toolbar->addWidget(filterInput_);
    root->addLayout(toolbar);

    tree_ = new QTreeWidget(this);
    tree_->setColumnCount(6);
    tree_->setHeaderLabels({QStringLiteral("Deck"), QStringLiteral("Games"), QStringLiteral("Wins"),
                            QStringLiteral("Losses"), QStringLiteral("Draws"),
                            QStringLiteral("Win %")});
    tree_->header()->setStretchLastSection(false);
    tree_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    tree_->setRootIsDecorated(true);
    root->addWidget(tree_, 1);

    connect(filterInput_, &QLineEdit::textChanged, this, [this](const QString& text) {
        filter_ = utf8(text);
        rebuildTree();
    });
    connect(tree_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item, int) {
        openSelected(item);
    });
    connect(tree_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item, int) {
        openSelected(item);
    });
    applyTheme();
}

void StatisticsPanel::loadFormat(std::int64_t formatId, std::int64_t rotationId) {
    formatId_ = formatId;
    rotationId_ = rotationId;
    filter_.clear();
    if (filterInput_ != nullptr) filterInput_->clear();
    refresh();
}

void StatisticsPanel::refresh() {
    rows_.clear();
    formatStats_ = {};
    std::string title = "Statistics";
    if (formatId_ > 0) {
        auto formats = ctx_.formats.listByGame(ctx_.config.current().selectedGameId);
        if (formats) {
            for (const auto& format : formats.value()) {
                if (format.id == formatId_) {
                    title = format.name;
                    break;
                }
            }
        }
        auto decks = ctx_.decks.listByFormat(formatId_, rotationId_);
        auto games = ctx_.games.listByFormat(formatId_, rotationId_);
        if (decks && games) {
            rows_ = computeDeckStatistics(decks.value(), games.value());
            formatStats_ = computeFormatStatistics(decks.value(), games.value());
        }
    }
    title_->setText(qstr(title));
    const auto& rec = formatStats_.overview;
    setStatCardValue(gamesCard_, QString::number(rec.total()));
    setStatCardValue(winsCard_, QString::number(rec.wins));
    setStatCardValue(lossesCard_, QString::number(rec.losses));
    setStatCardValue(drawsCard_, QString::number(rec.draws));
    setStatCardValue(winPctCard_, winPctLabel(rec));
    setStatCardValue(decksCard_, QString::number(formatStats_.decksPlayed));
    setStatCardValue(opponentsCard_, QString::number(formatStats_.uniqueOpponents));
    setStatCardValue(streakCard_, streakLabel(formatStats_.streak));
    fillRankedList(best_, formatStats_.bestDecks);
    fillRankedList(worst_, formatStats_.worstDecks);
    fillRankedList(mostPlayed_, formatStats_.mostPlayed);
    rebuildTree();
    applyTheme();
}

void StatisticsPanel::rebuildTree() {
    rebuilding_ = true;
    tree_->clear();
    for (const auto& row : rows_) {
        if (!rowMatches(row, filter_)) continue;
        auto* parent = new QTreeWidgetItem(tree_);
        parent->setText(0, qstr(row.name));
        setRecord(parent, row.aggregate);
        parent->setData(0, kScopeRole, static_cast<int>(DeckStatsScope::NameAggregate));
        parent->setData(0, kNameRole, qstr(row.name));
        if (row.variants.size() <= 1) continue;
        for (const auto& variant : row.variants) {
            if (!filter_.empty() && !containsCI(row.name, filter_) &&
                !containsCI(variant.deck.name, filter_) &&
                !containsCI(variant.deck.variant, filter_)) {
                continue;
            }
            auto* child = new QTreeWidgetItem(parent);
            if (variant.deck.variant.empty()) {
                child->setText(0, QStringLiteral("%1 (default)").arg(qstr(variant.deck.name)));
                child->setData(0, kScopeRole, static_cast<int>(DeckStatsScope::NameAggregate));
                child->setData(0, kNameRole, qstr(row.name));
            } else {
                child->setText(0, QStringLiteral("%1 (variante)").arg(qstr(variant.deck.variant)));
                child->setData(0, kScopeRole, static_cast<int>(DeckStatsScope::Variant));
                child->setData(0, kNameRole, qstr(row.name));
                child->setData(0, kVariantIdRole, static_cast<qlonglong>(variant.deck.id));
                child->setData(0, kVariantRole, qstr(variant.deck.variant));
            }
            setRecord(child, variant.record);
        }
        parent->setExpanded(false);
    }
    rebuilding_ = false;
}

void StatisticsPanel::openSelected(QTreeWidgetItem* item) {
    if (rebuilding_ || item == nullptr || !onOpen_) return;
    DeckStatsKey key;
    key.scope = static_cast<DeckStatsScope>(item->data(0, kScopeRole).toInt());
    key.deckName = utf8(item->data(0, kNameRole).toString());
    key.variantDeckId = item->data(0, kVariantIdRole).toLongLong();
    key.variant = utf8(item->data(0, kVariantRole).toString());
    if (key.deckName.empty()) return;
    onOpen_(key);
}

void StatisticsPanel::applyTheme() {
    const Theme theme = ctx_.config.current().theme;
    const QColor text = palette().color(QPalette::WindowText);
    paintStatCard(gamesCard_, text, theme);
    paintStatCard(winsCard_, dashboardPositive(theme), theme);
    paintStatCard(lossesCard_, dashboardNegative(theme), theme);
    paintStatCard(drawsCard_, text, theme);
    const auto pct = formatStats_.overview.winPercentage();
    paintStatCard(winPctCard_,
                  dashboardWinPctAccent(theme, pct.has_value(), pct.value_or(0.0)), theme);
    paintStatCard(decksCard_, text, theme);
    paintStatCard(opponentsCard_, text, theme);
    QColor streak = dashboardMuted(theme);
    if (formatStats_.streak > 0) streak = dashboardPositive(theme);
    if (formatStats_.streak < 0) streak = dashboardNegative(theme);
    paintStatCard(streakCard_, streak, theme);
    paintRankedList(best_, dashboardPositive(theme), theme);
    paintRankedList(worst_, dashboardNegative(theme), theme);
    paintRankedList(mostPlayed_, text, theme);
}

}  // namespace tracker::ui
