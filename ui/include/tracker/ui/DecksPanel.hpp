#pragma once

#include "tracker/domain/Deck.hpp"
#include "tracker/domain/DeckArchetype.hpp"

#include <QWidget>

#include <cstdint>
#include <string>
#include <vector>

class QComboBox;
class QLineEdit;
class QTextEdit;
class QTreeWidget;

namespace tracker::ui {

struct AppContext;

class DecksPanel : public QWidget {
public:
    DecksPanel(QWidget* parent, AppContext& ctx);

    void loadFormat(std::int64_t formatId, std::int64_t rotationId = 0);
    void applyTheme();

private:
    void onAdd();
    void onEdit(const Deck& deck);
    void onDelete(const Deck& deck);
    void onRenameGroup(const std::string& name);
    void fillArchetypeChoice();
    void refreshTree();
    [[nodiscard]] const Deck* deckById(std::int64_t id) const;

    AppContext& ctx_;
    std::int64_t formatId_{0};
    std::int64_t rotationId_{0};
    std::vector<DeckArchetype> archetypes_;
    std::vector<Deck> decks_;

    QLineEdit* name_{nullptr};
    QComboBox* archetype_{nullptr};
    QLineEdit* variant_{nullptr};
    QTextEdit* note_{nullptr};
    QTreeWidget* tree_{nullptr};
};

}  // namespace tracker::ui
