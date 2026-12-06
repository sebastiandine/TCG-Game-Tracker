#pragma once

#include "tracker/domain/Format.hpp"
#include "tracker/domain/Rotation.hpp"

#include <QDialog>

#include <vector>

class QComboBox;
class QLabel;

namespace tracker::ui {

struct AppContext;

class ExportGamesDialog : public QDialog {
public:
    explicit ExportGamesDialog(QWidget* parent, AppContext& ctx);

private:
    void onOk();
    void refreshRotations();

    AppContext& ctx_;
    std::vector<Format> formats_;
    std::vector<Rotation> rotations_;
    QComboBox* format_{nullptr};
    QLabel* rotationLabel_{nullptr};
    QComboBox* rotation_{nullptr};
    QComboBox* fileType_{nullptr};
};

}  // namespace tracker::ui
