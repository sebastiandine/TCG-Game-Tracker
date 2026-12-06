#pragma once

#include "tracker/services/DeckService.hpp"

#include <QDialog>

#include <cstdint>
#include <string>

class QLineEdit;

namespace tracker::ui {

class RenameDeckDialog : public QDialog {
public:
    RenameDeckDialog(QWidget* parent, DeckService& decks, std::int64_t formatId,
                     std::int64_t rotationId, const std::string& currentName);

private:
    void onOk();

    DeckService& decks_;
    std::int64_t formatId_;
    std::int64_t rotationId_;
    std::string currentName_;
    QLineEdit* name_{nullptr};
};

}  // namespace tracker::ui
