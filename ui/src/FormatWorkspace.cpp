#include "tracker/ui/FormatWorkspace.hpp"

#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/DeckStatisticsPanel.hpp"
#include "tracker/ui/DecksPanel.hpp"
#include "tracker/ui/GamesPanel.hpp"
#include "tracker/ui/StatisticsPanel.hpp"
#include "tracker/ui/UiText.hpp"

#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

namespace tracker::ui {
namespace {

constexpr int kFixedTabs = 3;

QString deckTabLabel(const DeckStatsKey& key) {
    if (key.scope == DeckStatsScope::NameAggregate) return qstr(key.deckName);
    QString text = qstr(key.deckName);
    if (!key.variant.empty()) text += QString::fromUtf8(" \xE2\x80\x94 ") + qstr(key.variant);
    return text;
}

}  // namespace

FormatWorkspace::FormatWorkspace(QWidget* parent, AppContext& ctx) : QWidget(parent), ctx_(ctx) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    tabs_ = new QTabWidget(this);
    tabs_->setTabsClosable(true);
    games_ = new GamesPanel(tabs_, ctx_);
    statistics_ = new StatisticsPanel(tabs_, ctx_, [this](const DeckStatsKey& key) { openDeckStats(key); });
    decks_ = new DecksPanel(tabs_, ctx_);
    tabs_->addTab(games_, QStringLiteral("Games"));
    tabs_->addTab(statistics_, QStringLiteral("Statistics"));
    tabs_->addTab(decks_, QStringLiteral("Decks"));
    hideFixedCloseButtons();
    root->addWidget(tabs_);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) { onTabChanged(index); });
    connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) { closeDeckTab(index); });
}

void FormatWorkspace::loadFormat(std::int64_t formatId, std::int64_t rotationId) {
    formatId_ = formatId;
    rotationId_ = rotationId;
    closeAllDeckTabs();
    decks_->loadFormat(formatId_, rotationId_);
    games_->loadFormat(formatId_, rotationId_);
    statistics_->loadFormat(formatId_, rotationId_);
}

void FormatWorkspace::applyTheme() {
    games_->applyTheme();
    statistics_->applyTheme();
    decks_->applyTheme();
    for (auto* panel : deckPanels_) {
        if (panel != nullptr) panel->applyTheme();
    }
}

void FormatWorkspace::openDeckStats(const DeckStatsKey& key) {
    for (std::size_t i = 0; i < deckKeys_.size(); ++i) {
        if (deckKeys_[i] == key) {
            tabs_->setCurrentIndex(kFixedTabs + static_cast<int>(i));
            return;
        }
    }
    auto* page = new DeckStatisticsPanel(tabs_, ctx_);
    page->load(formatId_, rotationId_, key);
    tabs_->addTab(page, deckTabLabel(key));
    deckKeys_.push_back(key);
    deckPanels_.push_back(page);
    hideFixedCloseButtons();
    tabs_->setCurrentIndex(tabs_->count() - 1);
}

void FormatWorkspace::closeDeckTab(int index) {
    if (index < kFixedTabs) return;
    const int deckIndex = index - kFixedTabs;
    if (deckIndex < 0 || static_cast<std::size_t>(deckIndex) >= deckKeys_.size()) return;
    const bool wasCurrent = tabs_->currentIndex() == index;
    tabs_->removeTab(index);
    deckKeys_.erase(deckKeys_.begin() + deckIndex);
    deckPanels_.erase(deckPanels_.begin() + deckIndex);
    if (wasCurrent) tabs_->setCurrentIndex(1);
    hideFixedCloseButtons();
}

void FormatWorkspace::closeAllDeckTabs() {
    while (tabs_->count() > kFixedTabs) {
        tabs_->removeTab(tabs_->count() - 1);
    }
    deckKeys_.clear();
    deckPanels_.clear();
    if (tabs_->currentIndex() >= kFixedTabs) tabs_->setCurrentIndex(1);
    hideFixedCloseButtons();
}

void FormatWorkspace::hideFixedCloseButtons() {
    auto* bar = tabs_->tabBar();
    for (int i = 0; i < kFixedTabs && i < bar->count(); ++i) {
        bar->setTabButton(i, QTabBar::RightSide, nullptr);
        bar->setTabButton(i, QTabBar::LeftSide, nullptr);
    }
}

void FormatWorkspace::onTabChanged(int index) {
    if (formatId_ <= 0 || index < 0) return;
    if (index == 0) games_->loadFormat(formatId_, rotationId_);
    if (index == 1) statistics_->loadFormat(formatId_, rotationId_);
    if (index >= kFixedTabs) {
        const int deckIndex = index - kFixedTabs;
        if (deckIndex >= 0 && static_cast<std::size_t>(deckIndex) < deckPanels_.size() &&
            deckPanels_[static_cast<std::size_t>(deckIndex)] != nullptr) {
            deckPanels_[static_cast<std::size_t>(deckIndex)]->load(
                formatId_, rotationId_, deckKeys_[static_cast<std::size_t>(deckIndex)]);
        }
    }
}

}  // namespace tracker::ui
