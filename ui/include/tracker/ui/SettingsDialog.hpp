#pragma once

#include "tracker/services/ConfigService.hpp"

#include <QDialog>

class QLineEdit;
class QComboBox;

namespace tracker::ui {

class SettingsDialog : public QDialog {
public:
    SettingsDialog(QWidget* parent, ConfigService& config);

private:
    void onBrowse();
    void onOk();

    ConfigService& config_;
    QLineEdit* dataDir_{nullptr};
    QComboBox* theme_{nullptr};
};

}  // namespace tracker::ui
