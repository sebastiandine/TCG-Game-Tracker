#pragma once

#include "tracker/domain/DeckStatistics.hpp"
#include "tracker/ui/StatsWidgets.hpp"

#include <QWidget>

#include <cstdint>
#include <string>
#include <vector>

class QEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QTableWidget;
class QVBoxLayout;

namespace tracker::ui {

struct AppContext;

class DeckStatisticsPanel : public QWidget {
public:
    DeckStatisticsPanel(QWidget* parent, AppContext& ctx);

    void load(std::int64_t formatId, std::int64_t rotationId, const DeckStatsKey& key);
    void applyTheme();
    [[nodiscard]] const std::string& title() const { return title_; }

private:
    struct MatchupTable {
        QTableWidget* list{nullptr};
        std::vector<MatchupStats> rows;
        int sortCol{5};
        bool sortAsc{false};
    };

    void refresh();
    void refillTable(MatchupTable& table);
    void refillNotes(const std::vector<OpenNote>& notes);
    void selectNote(int index);
    void paintNoteRows();
    bool eventFilter(QObject* watched, QEvent* event) override;
    void onApprove();
    void selectMatchupView(bool archetypes);
    void onColumnClick(QTableWidget* list, int column);
    MatchupTable* tableFor(QTableWidget* list);

    AppContext& ctx_;
    std::int64_t formatId_{0};
    std::int64_t rotationId_{0};
    DeckStatsKey key_{};
    std::string title_;
    MatchRecord overview_{};
    std::string filter_;
    std::vector<OpenNote> notes_;
    int selectedNote_{-1};
    int approvedNote_{-1};

    QLabel* titleLabel_{nullptr};
    StatCard gamesCard_{};
    StatCard winsCard_{};
    StatCard lossesCard_{};
    StatCard drawsCard_{};
    StatCard winPctCard_{};
    RankedList best_{};
    RankedList worst_{};
    QLabel* notesHeading_{nullptr};
    QLabel* notesEmpty_{nullptr};
    QWidget* notesContent_{nullptr};
    QScrollArea* notesScroll_{nullptr};
    QVBoxLayout* notesLayout_{nullptr};
    struct NoteRow {
        QFrame* frame{nullptr};
        QLabel* name{nullptr};
        QLabel* date{nullptr};
        QLabel* preview{nullptr};
    };
    std::vector<NoteRow> noteRows_;
    QLabel* detailOpponent_{nullptr};
    QLabel* detailDate_{nullptr};
    QPlainTextEdit* detailNotes_{nullptr};
    QPushButton* archetypesBtn_{nullptr};
    QPushButton* decksBtn_{nullptr};
    QLineEdit* filterInput_{nullptr};
    QStackedWidget* matchups_{nullptr};
    MatchupTable vsArchetypes_{};
    MatchupTable vsDecks_{};
};

}  // namespace tracker::ui
