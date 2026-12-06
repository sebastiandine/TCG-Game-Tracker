#include "tracker/ui/RenameDeckDialog.hpp"

#include "tracker/ui/UiText.hpp"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace tracker::ui {

RenameDeckDialog::RenameDeckDialog(QWidget* parent, DeckService& decks,
                                   std::int64_t formatId, std::int64_t rotationId,
                                   const std::string& currentName)
    : QDialog(parent),
      decks_(decks),
      formatId_(formatId),
      rotationId_(rotationId),
      currentName_(currentName) {
    setWindowTitle(QStringLiteral("Rename Deck"));
    resize(420, 150);
    auto* root = new QVBoxLayout(this);
    name_ = new QLineEdit(qstr(currentName), this);
    name_->selectAll();
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Deck name:"), name_);
    root->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    name_->setFocus();
}

void RenameDeckDialog::onOk() {
    auto result = decks_.renameFamily(formatId_, currentName_, utf8(name_->text()), rotationId_);
    if (!result) {
        showError(this, qstr(result.error()));
        return;
    }
    accept();
}

}  // namespace tracker::ui
