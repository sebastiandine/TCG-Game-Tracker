#pragma once

#include "tracker/services/GameTypeService.hpp"

#include <QDialog>

#include <cstdint>

class QComboBox;
class QLineEdit;

namespace tracker::ui {

class CreateGameTypeDialog : public QDialog {
public:
    CreateGameTypeDialog(QWidget* parent, GameTypeService& gameTypes, std::int64_t gameId);

private:
    void onOk();

    GameTypeService& gameTypes_;
    std::int64_t gameId_;
    QLineEdit* name_{nullptr};
    QComboBox* comp_{nullptr};
    QComboBox* medium_{nullptr};
};

}  // namespace tracker::ui
