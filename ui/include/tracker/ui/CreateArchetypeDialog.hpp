#pragma once

#include "tracker/domain/DeckArchetype.hpp"
#include "tracker/services/DeckService.hpp"

#include <QDialog>

#include <cstdint>

class QLineEdit;

namespace tracker::ui {

class CreateArchetypeDialog : public QDialog {
public:
    CreateArchetypeDialog(QWidget* parent, DeckService& decks, std::int64_t gameId);

private:
    void onOk();

    DeckService& decks_;
    std::int64_t gameId_;
    QLineEdit* name_{nullptr};
};

}  // namespace tracker::ui
