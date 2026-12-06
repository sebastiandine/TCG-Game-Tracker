#include "tracker/ui/DeckStatisticsPanel.hpp"

#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/Theme.hpp"
#include "tracker/ui/UiText.hpp"

#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace tracker::ui {
namespace {

enum { kColName = 0, kColGames, kColWins, kColLosses, kColDraws, kColWinPct };

std::string lowerAscii(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

int compareMatchup(const MatchupStats& a, const MatchupStats& b, int column) {
    auto cmpInt = [](int left, int right) { return left < right ? -1 : left > right ? 1 : 0; };
    switch (column) {
        case kColName: {
            const auto left = lowerAscii(a.label);
            const auto right = lowerAscii(b.label);
            if (left < right) return -1;
            if (left > right) return 1;
            return 0;
        }
        case kColGames: return cmpInt(a.record.total(), b.record.total());
        case kColWins: return cmpInt(a.record.wins, b.record.wins);
        case kColLosses: return cmpInt(a.record.losses, b.record.losses);
        case kColDraws: return cmpInt(a.record.draws, b.record.draws);
        default: {
            const double left = a.record.winPercentage().value_or(-1.0);
            const double right = b.record.winPercentage().value_or(-1.0);
            if (left < right) return -1;
            if (left > right) return 1;
            return cmpInt(a.record.total(), b.record.total());
        }
    }
}

void sortRows(std::vector<MatchupStats>& rows, int column, bool ascending) {
    std::stable_sort(rows.begin(), rows.end(),
                     [column, ascending](const MatchupStats& a, const MatchupStats& b) {
                         const int cmp = compareMatchup(a, b, column);
                         if (cmp == 0) return lowerAscii(a.label) < lowerAscii(b.label);
                         return ascending ? cmp < 0 : cmp > 0;
                     });
}

QTableWidget* makeTable(QWidget* parent, const char* firstColumn) {
    auto* table = new QTableWidget(parent);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({QString::fromUtf8(firstColumn), QStringLiteral("Games"),
                                      QStringLiteral("Wins"), QStringLiteral("Losses"),
                                      QStringLiteral("Draws"), QStringLiteral("Win %")});
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    table->setSortingEnabled(false);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    return table;
}

QString notePreview(const std::string& notes) {
    std::string line;
    bool pendingSpace = false;
    for (char c : notes) {
        if (c == '\n' || c == '\r' || c == '\t') {
            pendingSpace = !line.empty();
            continue;
        }
        if (c == ' ' && (line.empty() || pendingSpace)) {
            pendingSpace = true;
            continue;
        }
        if (pendingSpace) {
            line.push_back(' ');
            pendingSpace = false;
        }
        line.push_back(c);
    }
    return qstr(line);
}

}  // namespace

DeckStatisticsPanel::DeckStatisticsPanel(QWidget* parent, AppContext& ctx)
    : QWidget(parent), ctx_(ctx) {
    auto* root = new QVBoxLayout(this);
    titleLabel_ = new QLabel(this);
    QFont titleFont = titleLabel_->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleLabel_->setFont(titleFont);
    root->addWidget(titleLabel_);

    auto* kpi = new QHBoxLayout;
    buildStatCard(this, gamesCard_, "Games");
    buildStatCard(this, winsCard_, "Wins");
    buildStatCard(this, lossesCard_, "Losses");
    buildStatCard(this, drawsCard_, "Draws");
    buildStatCard(this, winPctCard_, "Win %");
    addDashboardItems(kpi, {gamesCard_.panel, winsCard_.panel, lossesCard_.panel, drawsCard_.panel,
                            winPctCard_.panel});
    root->addLayout(kpi);

    auto* highlights = new QHBoxLayout;
    buildRankedList(this, best_, "Best matchups", "No matchups yet");
    buildRankedList(this, worst_, "Worst matchups", "No matchups yet");
    addDashboardItems(highlights, {best_.panel, worst_.panel});
    root->addLayout(highlights);

    notesHeading_ = new QLabel(QStringLiteral("Open Notes"), this);
    QFont notesFont = notesHeading_->font();
    notesFont.setBold(true);
    notesHeading_->setFont(notesFont);
    root->addWidget(notesHeading_);
    notesEmpty_ = new QLabel(QStringLiteral("No open notes"), this);
    root->addWidget(notesEmpty_);
    notesContent_ = new QWidget(this);
    auto* grid = new QGridLayout(notesContent_);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(6);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 2);
    grid->setRowStretch(1, 1);

    notesScroll_ = new QScrollArea(notesContent_);
    notesScroll_->setWidgetResizable(true);
    notesScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    notesScroll_->setFrameShape(QFrame::StyledPanel);
    notesScroll_->setMinimumWidth(240);
    auto* notesHost = new QWidget(notesScroll_);
    notesLayout_ = new QVBoxLayout(notesHost);
    notesLayout_->setContentsMargins(4, 4, 4, 4);
    notesLayout_->setSpacing(4);
    notesLayout_->addStretch(1);
    notesScroll_->setWidget(notesHost);

    auto* header = new QWidget(notesContent_);
    auto* headerRow = new QHBoxLayout(header);
    headerRow->setContentsMargins(0, 0, 0, 0);
    detailOpponent_ = new QLabel(header);
    QFont nameFont = detailOpponent_->font();
    nameFont.setBold(true);
    detailOpponent_->setFont(nameFont);
    detailDate_ = new QLabel(header);
    auto* approve = new QPushButton(QStringLiteral("Approve"), header);
    headerRow->addWidget(detailOpponent_, 1);
    headerRow->addWidget(detailDate_);
    headerRow->addWidget(approve);
    detailNotes_ = new QPlainTextEdit(notesContent_);
    detailNotes_->setReadOnly(true);
    detailNotes_->setFrameShape(QFrame::StyledPanel);

    grid->addWidget(header, 0, 1);
    grid->addWidget(notesScroll_, 1, 0);
    grid->addWidget(detailNotes_, 1, 1);
    notesContent_->setMinimumHeight(220);
    notesContent_->hide();
    root->addWidget(notesContent_);

    auto* toolbar = new QHBoxLayout;
    archetypesBtn_ = new QPushButton(QStringLiteral("Archetypes"), this);
    decksBtn_ = new QPushButton(QStringLiteral("Decks"), this);
    archetypesBtn_->setCheckable(true);
    decksBtn_->setCheckable(true);
    archetypesBtn_->setChecked(true);
    filterInput_ = new QLineEdit(this);
    filterInput_->setPlaceholderText(QStringLiteral("Filter matchups..."));
    filterInput_->setFixedWidth(220);
    toolbar->addWidget(archetypesBtn_);
    toolbar->addWidget(decksBtn_);
    toolbar->addStretch(1);
    toolbar->addWidget(filterInput_);
    root->addLayout(toolbar);

    matchups_ = new QStackedWidget(this);
    vsArchetypes_.list = makeTable(matchups_, "Archetype");
    vsDecks_.list = makeTable(matchups_, "Deck");
    matchups_->addWidget(vsArchetypes_.list);
    matchups_->addWidget(vsDecks_.list);
    root->addWidget(matchups_, 1);

    connect(approve, &QPushButton::clicked, this, [this] { onApprove(); });
    connect(archetypesBtn_, &QPushButton::clicked, this, [this] { selectMatchupView(true); });
    connect(decksBtn_, &QPushButton::clicked, this, [this] { selectMatchupView(false); });
    connect(filterInput_, &QLineEdit::textChanged, this, [this](const QString& text) {
        filter_ = utf8(text);
        refillTable(vsArchetypes_);
        refillTable(vsDecks_);
    });
    connect(vsArchetypes_.list->horizontalHeader(), &QHeaderView::sectionClicked, this,
            [this](int column) { onColumnClick(vsArchetypes_.list, column); });
    connect(vsDecks_.list->horizontalHeader(), &QHeaderView::sectionClicked, this,
            [this](int column) { onColumnClick(vsDecks_.list, column); });
    applyTheme();
}

void DeckStatisticsPanel::load(std::int64_t formatId, std::int64_t rotationId,
                              const DeckStatsKey& key) {
    formatId_ = formatId;
    rotationId_ = rotationId;
    key_ = key;
    refresh();
}

void DeckStatisticsPanel::refresh() {
    DeckDetailStatistics stats;
    if (formatId_ > 0) {
        auto decks = ctx_.decks.listByFormat(formatId_, rotationId_);
        auto games = ctx_.games.listByFormat(formatId_, rotationId_);
        auto archetypes = ctx_.decks.listByGame(ctx_.config.current().selectedGameId);
        if (decks && games && archetypes) {
            stats = computeDeckDetailStatistics(decks.value(), archetypes.value(), games.value(),
                                                key_);
        }
    }
    title_ = stats.title;
    titleLabel_->setText(qstr(title_));
    overview_ = stats.overview;
    setStatCardValue(gamesCard_, QString::number(overview_.total()));
    setStatCardValue(winsCard_, QString::number(overview_.wins));
    setStatCardValue(lossesCard_, QString::number(overview_.losses));
    setStatCardValue(drawsCard_, QString::number(overview_.draws));
    setStatCardValue(winPctCard_, winPctLabel(overview_));
    fillRankedList(best_, stats.bestMatchups);
    fillRankedList(worst_, stats.worstMatchups);
    refillNotes(stats.openNotes);
    vsArchetypes_.rows = stats.vsArchetypes;
    vsDecks_.rows = stats.vsDecks;
    refillTable(vsArchetypes_);
    refillTable(vsDecks_);
    applyTheme();
}

void DeckStatisticsPanel::refillTable(MatchupTable& table) {
    sortRows(table.rows, table.sortCol, table.sortAsc);
    std::vector<MatchupStats> visible;
    for (const auto& row : table.rows) {
        if (containsCI(row.label, filter_)) visible.push_back(row);
    }
    table.list->setRowCount(static_cast<int>(visible.size()));
    for (int i = 0; i < static_cast<int>(visible.size()); ++i) {
        const auto& row = visible[static_cast<std::size_t>(i)];
        const QString cells[] = {qstr(row.label),
                                 QString::number(row.record.total()),
                                 QString::number(row.record.wins),
                                 QString::number(row.record.losses),
                                 QString::number(row.record.draws),
                                 winPctLabel(row.record)};
        for (int column = 0; column < 6; ++column) {
            auto* item = new QTableWidgetItem(cells[column]);
            if (column > 0) item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            table.list->setItem(i, column, item);
        }
    }
    table.list->horizontalHeader()->setSortIndicatorShown(true);
    table.list->horizontalHeader()->setSortIndicator(
        table.sortCol, table.sortAsc ? Qt::AscendingOrder : Qt::DescendingOrder);
}

void DeckStatisticsPanel::refillNotes(const std::vector<OpenNote>& notes) {
    notes_ = notes;
    noteRows_.clear();
    while (notesLayout_->count() > 1) {
        QLayoutItem* item = notesLayout_->takeAt(0);
        delete item->widget();
        delete item;
    }
    const bool empty = notes.empty();
    notesHeading_->setText(empty ? QStringLiteral("Open Notes")
                                 : QStringLiteral("Open Notes (%1)").arg(notes.size()));
    notesEmpty_->setVisible(empty);
    notesContent_->setVisible(!empty);

    QFont nameFont = font();
    nameFont.setBold(true);
    const QFontMetrics metrics(font());
    const int textWidth = qMax(notesScroll_->viewport()->width() - 24, 160);
    for (int i = 0; i < static_cast<int>(notes.size()); ++i) {
        const auto& note = notes[static_cast<std::size_t>(i)];
        auto* frame = new QFrame(notesScroll_->widget());
        frame->setCursor(Qt::PointingHandCursor);
        frame->setProperty("noteIndex", i);
        frame->installEventFilter(this);
        auto* column = new QVBoxLayout(frame);
        column->setContentsMargins(8, 6, 8, 6);
        column->setSpacing(0);
        auto* name = new QLabel(qstr(note.opponentDeck), frame);
        name->setFont(nameFont);
        auto* date = new QLabel(qstr(note.game.playedOn), frame);
        auto* preview = new QLabel(
            metrics.elidedText(notePreview(note.game.notes), Qt::ElideRight, textWidth), frame);
        for (QLabel* label : {name, date, preview}) {
            label->setAttribute(Qt::WA_TransparentForMouseEvents);
            label->setTextInteractionFlags(Qt::NoTextInteraction);
            column->addWidget(label);
        }
        notesLayout_->insertWidget(notesLayout_->count() - 1, frame);
        noteRows_.push_back(NoteRow{frame, name, date, preview});
    }

    int select = 0;
    if (approvedNote_ >= 0) {
        select = static_cast<std::size_t>(approvedNote_) < notes.size()
                     ? approvedNote_
                     : (notes.empty() ? -1 : static_cast<int>(notes.size()) - 1);
        approvedNote_ = -1;
    } else if (selectedNote_ >= 0 && static_cast<std::size_t>(selectedNote_) < notes.size()) {
        select = selectedNote_;
    }
    if (empty) {
        selectedNote_ = -1;
        detailOpponent_->clear();
        detailDate_->clear();
        detailNotes_->clear();
    } else {
        selectNote(select);
    }
}

void DeckStatisticsPanel::paintNoteRows() {
    const QPalette app = palette();
    for (int i = 0; i < static_cast<int>(noteRows_.size()); ++i) {
        const bool selected = i == selectedNote_;
        QPalette row = app;
        row.setColor(QPalette::Window,
                     selected ? app.color(QPalette::Highlight) : app.color(QPalette::Base));
        row.setColor(QPalette::WindowText,
                     selected ? app.color(QPalette::HighlightedText) : app.color(QPalette::Text));
        NoteRow& note = noteRows_[static_cast<std::size_t>(i)];
        note.frame->setAutoFillBackground(true);
        note.frame->setPalette(row);
        for (QLabel* label : {note.name, note.date, note.preview}) {
            label->setAutoFillBackground(true);
            label->setPalette(row);
        }
    }
}

bool DeckStatisticsPanel::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        const QVariant index = watched->property("noteIndex");
        if (index.isValid()) {
            selectNote(index.toInt());
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void DeckStatisticsPanel::selectNote(int index) {
    if (notes_.empty() || index < 0 || static_cast<std::size_t>(index) >= notes_.size()) {
        selectedNote_ = -1;
        paintNoteRows();
        return;
    }
    selectedNote_ = index;
    const OpenNote& note = notes_[static_cast<std::size_t>(index)];
    detailOpponent_->setText(qstr(note.opponentDeck));
    detailDate_->setText(qstr(note.game.playedOn));
    detailNotes_->setPlainText(qstr(note.game.notes));
    paintNoteRows();
}

void DeckStatisticsPanel::onApprove() {
    if (selectedNote_ < 0 || static_cast<std::size_t>(selectedNote_) >= notes_.size()) return;
    const OpenNote note = notes_[static_cast<std::size_t>(selectedNote_)];
    if (!confirmYes(this,
                    QStringLiteral("Clear this note from the game vs %1? You can copy the text "
                                   "first. This cannot be undone.")
                        .arg(qstr(note.opponentDeck)),
                    QStringLiteral("Approve note"))) {
        return;
    }
    approvedNote_ = selectedNote_;
    auto result = ctx_.games.clearNotes(note.game);
    if (!result) {
        approvedNote_ = -1;
        showError(this, qstr(result.error()));
        return;
    }
    refresh();
}

void DeckStatisticsPanel::selectMatchupView(bool archetypes) {
    archetypesBtn_->setChecked(archetypes);
    decksBtn_->setChecked(!archetypes);
    matchups_->setCurrentIndex(archetypes ? 0 : 1);
}

DeckStatisticsPanel::MatchupTable* DeckStatisticsPanel::tableFor(QTableWidget* list) {
    if (list == vsArchetypes_.list) return &vsArchetypes_;
    if (list == vsDecks_.list) return &vsDecks_;
    return nullptr;
}

void DeckStatisticsPanel::onColumnClick(QTableWidget* list, int column) {
    MatchupTable* table = tableFor(list);
    if (table == nullptr || column < 0) return;
    if (column == table->sortCol) {
        table->sortAsc = !table->sortAsc;
    } else {
        table->sortCol = column;
        table->sortAsc = column == kColName;
    }
    refillTable(*table);
}

void DeckStatisticsPanel::applyTheme() {
    const Theme theme = ctx_.config.current().theme;
    const QColor text = palette().color(QPalette::WindowText);
    paintStatCard(gamesCard_, text, theme);
    paintStatCard(winsCard_, dashboardPositive(theme), theme);
    paintStatCard(lossesCard_, dashboardNegative(theme), theme);
    paintStatCard(drawsCard_, text, theme);
    const auto pct = overview_.winPercentage();
    paintStatCard(winPctCard_, dashboardWinPctAccent(theme, pct.has_value(), pct.value_or(0.0)),
                  theme);
    paintRankedList(best_, dashboardPositive(theme), theme);
    paintRankedList(worst_, dashboardNegative(theme), theme);
    paintNoteRows();
}

}  // namespace tracker::ui
