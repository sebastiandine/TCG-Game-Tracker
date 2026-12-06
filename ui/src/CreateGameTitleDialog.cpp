#include "tracker/ui/CreateGameTitleDialog.hpp"

#include "tracker/ui/UiText.hpp"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace tracker::ui {

CreateGameTitleDialog::CreateGameTitleDialog(QWidget* parent, GameTitleService& gameTitles)
    : QDialog(parent), gameTitles_(gameTitles) {
    setWindowTitle(QStringLiteral("Create Game"));
    resize(400, 140);
    auto* root = new QVBoxLayout(this);
    name_ = new QLineEdit(this);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Game name:"), name_);
    root->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    name_->setFocus();
}

void CreateGameTitleDialog::onOk() {
    auto result = gameTitles_.create(utf8(name_->text()));
    if (!result) {
        showError(this, qstr(result.error()));
        return;
    }
    created_ = std::move(result.value());
    accept();
}

}  // namespace tracker::ui
