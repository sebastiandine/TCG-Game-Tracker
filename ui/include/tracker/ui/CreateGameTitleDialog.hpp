#pragma once

#include "tracker/domain/GameTitle.hpp"
#include "tracker/services/GameTitleService.hpp"

#include <QDialog>

class QLineEdit;

namespace tracker::ui {

class CreateGameTitleDialog : public QDialog {
public:
    CreateGameTitleDialog(QWidget* parent, GameTitleService& gameTitles);
    [[nodiscard]] const GameTitle& createdGame() const noexcept { return created_; }

private:
    void onOk();

    GameTitleService& gameTitles_;
    GameTitle created_;
    QLineEdit* name_{nullptr};
};

}  // namespace tracker::ui
