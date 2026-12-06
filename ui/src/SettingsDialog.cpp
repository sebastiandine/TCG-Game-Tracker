#include "tracker/ui/SettingsDialog.hpp"

#include "tracker/domain/Enums.hpp"
#include "tracker/ui/UiText.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <filesystem>

namespace tracker::ui {

SettingsDialog::SettingsDialog(QWidget* parent, ConfigService& config)
    : QDialog(parent), config_(config) {
    setWindowTitle(QStringLiteral("Settings"));
    resize(560, 180);

    auto* root = new QVBoxLayout(this);
    auto* dirRow = new QHBoxLayout;
    dataDir_ = new QLineEdit(qstr(config_.current().dataStorage), this);
    auto* browse = new QPushButton(QStringLiteral("Browse..."), this);
    dirRow->addWidget(dataDir_, 1);
    dirRow->addWidget(browse);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Data directory:"), dirRow);

    theme_ = new QComboBox(this);
    theme_->addItems({QStringLiteral("Light"), QStringLiteral("Dark")});
    theme_->setCurrentIndex(config_.current().theme == Theme::Dark ? 1 : 0);
    form->addRow(QStringLiteral("Theme:"), theme_);
    root->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(browse, &QPushButton::clicked, this, [this] { onBrowse(); });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void SettingsDialog::onBrowse() {
    const QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Choose data directory"), dataDir_->text());
    if (!dir.isEmpty()) dataDir_->setText(dir);
}

void SettingsDialog::onOk() {
    const QString dirValue = dataDir_->text().trimmed();
    if (dirValue.isEmpty()) {
        showError(this, QStringLiteral("Data directory must not be empty."));
        return;
    }
    auto cfg = config_.current();
    cfg.dataStorage = std::filesystem::path(dirValue.toStdWString()).generic_string();
    cfg.theme = theme_->currentIndex() == 1 ? Theme::Dark : Theme::Light;
    auto result = config_.store(cfg);
    if (!result) {
        showError(this, QStringLiteral("Failed to save settings: %1").arg(qstr(result.error())));
        return;
    }
    accept();
}

}  // namespace tracker::ui
