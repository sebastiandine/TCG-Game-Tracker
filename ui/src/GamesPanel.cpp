#include "tracker/ui/GamesPanel.hpp"

#include "tracker/domain/Enums.hpp"
#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/GameDialog.hpp"
#include "tracker/ui/RotationFields.hpp"
#include "tracker/ui/Theme.hpp"
#include "tracker/ui/UiText.hpp"

#include <QHeaderView>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace tracker::ui {
namespace {

constexpr int kColumnCount = 7;

std::string deckDisplayName(const std::vector<Deck>& decks, std::int64_t id) {
    for (const auto& deck : decks) {
        if (deck.id == id) {
            if (deck.variant.empty()) return deck.name;
            return deck.name + " (" + deck.variant + ")";
        }
    }
    return "?";
}

std::string gameTypeName(const std::vector<GameType>& types, std::int64_t id) {
    for (const auto& type : types) {
        if (type.id == id) return type.name;
    }
    return "?";
}

}  // namespace

GamesPanel::GamesPanel(QWidget* parent, AppContext& ctx) : QWidget(parent), ctx_(ctx) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(4, 4, 4, 4);
    auto* toolbar = new QHBoxLayout;
    addButton_ = new QPushButton(this);
    addButton_->setIcon(addIcon(palette().color(QPalette::ButtonText)));
    addButton_->setToolTip(QStringLiteral("Add Game"));
    addButton_->setFixedSize(28, 28);
    filterInput_ = new QLineEdit(this);
    filterInput_->setPlaceholderText(QStringLiteral("Filter games..."));
    filterInput_->setFixedWidth(260);
    toolbar->addWidget(addButton_);
    toolbar->addStretch(1);
    toolbar->addWidget(filterInput_);
    root->addLayout(toolbar);

    table_ = new QTableWidget(this);
    table_->setColumnCount(kColumnCount);
    table_->setHorizontalHeaderLabels({QStringLiteral("Date"), QStringLiteral("Deck"),
                                       QStringLiteral("Opponent Deck"), QStringLiteral("Result"),
                                       QStringLiteral("Game Type"), QStringLiteral("Opponent"),
                                       QStringLiteral("Notes")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->hide();
    table_->horizontalHeader()->setSortIndicatorShown(false);
    table_->setSortingEnabled(false);
    root->addWidget(table_, 1);

    connect(addButton_, &QPushButton::clicked, this, [this] { onAdd(); });
    connect(filterInput_, &QLineEdit::textChanged, this, [this](const QString& text) {
        filter_ = utf8(text);
        rebuildRows();
    });
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { onEditRow(row); });
    connect(table_->horizontalHeader(), &QHeaderView::sectionClicked, this,
            [this](int column) { onColumnClick(column); });
}

void GamesPanel::onAdd() {
    if (formatId_ <= 0) return;
    auto deckResult = ctx_.decks.listByFormat(formatId_, rotationId_);
    if (!deckResult) return;
    decks_ = std::move(deckResult.value());
    if (decks_.empty()) {
        showInfo(this, QStringLiteral("Please add at least one deck first."),
                 QStringLiteral("No Decks"));
        return;
    }
    auto typeResult = ctx_.gameTypes.listByGame(ctx_.config.current().selectedGameId);
    if (!typeResult) return;
    gameTypes_ = std::move(typeResult.value());
    if (gameTypes_.empty()) {
        showInfo(this, QStringLiteral("Please add at least one game type first."),
                 QStringLiteral("No Game Types"));
        return;
    }
    if (!confirmOlderRotation(this, ctx_.formats, formatId_, rotationId_,
                              QStringLiteral("Record this game in it anyway?"))) {
        return;
    }
    GameDialog dialog(this, ctx_, formatId_, decks_, gameTypes_, std::nullopt, lastDeckId_,
                      lastGameTypeId_, rotationId_);
    if (dialog.exec() == QDialog::Accepted) {
        lastDeckId_ = dialog.savedGame().deckId;
        lastGameTypeId_ = dialog.savedGame().gameTypeId;
        refreshList();
    }
}

void GamesPanel::onEditRow(int row) {
    if (rebuilding_ || row < 0 || static_cast<std::size_t>(row) >= visible_.size()) return;
    const Game& game = *visible_[static_cast<std::size_t>(row)];
    auto deckResult = ctx_.decks.listByFormat(formatId_, rotationId_);
    if (!deckResult) return;
    decks_ = std::move(deckResult.value());
    auto typeResult = ctx_.gameTypes.listByGame(ctx_.config.current().selectedGameId);
    if (!typeResult) return;
    gameTypes_ = std::move(typeResult.value());
    GameDialog dialog(this, ctx_, formatId_, decks_, gameTypes_, game, lastDeckId_,
                      lastGameTypeId_);
    if (dialog.exec() == QDialog::Accepted) {
        lastDeckId_ = dialog.savedGame().deckId;
        lastGameTypeId_ = dialog.savedGame().gameTypeId;
        refreshList();
    }
}

void GamesPanel::onColumnClick(int column) {
    if (column == sortCol_) {
        sortAsc_ = !sortAsc_;
    } else {
        sortCol_ = column;
        sortAsc_ = true;
    }
    table_->horizontalHeader()->setSortIndicatorShown(true);
    table_->horizontalHeader()->setSortIndicator(
        sortCol_, sortAsc_ ? Qt::AscendingOrder : Qt::DescendingOrder);
    rebuildRows();
}

QString GamesPanel::cellText(const Game& game, int column) const {
    switch (column) {
        case 0: return qstr(game.playedOn);
        case 1: return qstr(deckDisplayName(decks_, game.deckId));
        case 2: return qstr(deckDisplayName(decks_, game.opponentDeckId));
        case 3:
            return qstr(std::string(to_string(game.result)) + " (" +
                        std::string(to_string(game.score)) + ")");
        case 4: return qstr(gameTypeName(gameTypes_, game.gameTypeId));
        case 5: return qstr(game.opponent);
        case 6: return qstr(game.notes);
        default: return {};
    }
}

bool GamesPanel::matchesFilter(const Game& game) const {
    if (filter_.empty()) return true;
    for (int column = 0; column < kColumnCount; ++column) {
        if (containsCI(utf8(cellText(game, column)), filter_)) return true;
    }
    return false;
}

void GamesPanel::refreshList() {
    auto result = ctx_.games.listByFormat(formatId_, rotationId_);
    if (!result) return;
    allGames_ = std::move(result.value());
    auto deckResult = ctx_.decks.listByFormat(formatId_, rotationId_);
    if (deckResult) decks_ = std::move(deckResult.value());
    auto typeResult = ctx_.gameTypes.listByGame(ctx_.config.current().selectedGameId);
    if (typeResult) gameTypes_ = std::move(typeResult.value());
    if (lastDeckId_ == 0 && !allGames_.empty()) lastDeckId_ = allGames_.front().deckId;
    if (lastGameTypeId_ == 0 && !allGames_.empty()) lastGameTypeId_ = allGames_.front().gameTypeId;
    rebuildRows();
}

void GamesPanel::rebuildRows() {
    if (table_ == nullptr) return;
    rebuilding_ = true;
    visible_.clear();
    for (auto& game : allGames_) {
        if (matchesFilter(game)) visible_.push_back(&game);
    }
    if (sortCol_ >= 0) {
        std::stable_sort(visible_.begin(), visible_.end(), [this](const Game* a, const Game* b) {
            const QString left = cellText(*a, sortCol_);
            const QString right = cellText(*b, sortCol_);
            const int cmp = QString::compare(left, right, Qt::CaseInsensitive);
            return sortAsc_ ? cmp < 0 : cmp > 0;
        });
    }
    table_->setRowCount(static_cast<int>(visible_.size()));
    for (int row = 0; row < static_cast<int>(visible_.size()); ++row) {
        for (int column = 0; column < kColumnCount; ++column) {
            table_->setItem(row, column,
                            new QTableWidgetItem(cellText(*visible_[static_cast<std::size_t>(row)],
                                                          column)));
        }
    }
    rebuilding_ = false;
}

void GamesPanel::loadFormat(std::int64_t formatId, std::int64_t rotationId) {
    formatId_ = formatId;
    rotationId_ = rotationId;
    lastDeckId_ = 0;
    lastGameTypeId_ = 0;
    sortCol_ = -1;
    sortAsc_ = false;
    filter_.clear();
    if (filterInput_) filterInput_->clear();
    if (table_) table_->horizontalHeader()->setSortIndicatorShown(false);
    refreshList();
}

void GamesPanel::applyTheme() {
    if (addButton_ != nullptr) {
        addButton_->setIcon(addIcon(palette().color(QPalette::ButtonText)));
    }
}

}  // namespace tracker::ui
