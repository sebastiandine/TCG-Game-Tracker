#pragma once

#include "tracker/domain/Deck.hpp"
#include "tracker/domain/DeckArchetype.hpp"

#include <QDialog>

#include <vector>

class QComboBox;
class QLineEdit;
class QTextEdit;

namespace tracker::ui {

struct AppContext;

class EditDeckDialog : public QDialog {
public:
    EditDeckDialog(QWidget* parent, AppContext& ctx, const Deck& deck,
                   const std::vector<DeckArchetype>& archetypes);

private:
    void onOk();
    void onDelete();

    AppContext& ctx_;
    Deck original_;
    std::vector<DeckArchetype> archetypes_;
    QLineEdit* name_{nullptr};
    QComboBox* archetype_{nullptr};
    QLineEdit* variant_{nullptr};
    QTextEdit* note_{nullptr};
};

}  // namespace tracker::ui
