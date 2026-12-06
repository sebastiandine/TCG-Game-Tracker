#include "tracker/ui/CreateArchetypeDialog.hpp"

#include "tracker/ui/UiText.hpp"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace tracker::ui {

CreateArchetypeDialog::CreateArchetypeDialog(QWidget* parent, DeckService& decks,
                                             std::int64_t gameId)
    : QDialog(parent), decks_(decks), gameId_(gameId) {
    setWindowTitle(QStringLiteral("Create Archetype"));
    resize(400, 140);
    auto* root = new QVBoxLayout(this);
    name_ = new QLineEdit(this);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Archetype name:"), name_);
    root->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    name_->setFocus();
}

void CreateArchetypeDialog::onOk() {
    auto result = decks_.createArchetype(gameId_, utf8(name_->text()));
    if (!result) {
        showError(this, qstr(result.error()));
        return;
    }
    accept();
}

}  // namespace tracker::ui
