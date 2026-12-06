#include "tracker/ui/EditDeckDialog.hpp"

#include "tracker/ui/AppContext.hpp"
#include "tracker/ui/DeckDelete.hpp"
#include "tracker/ui/UiText.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

namespace tracker::ui {

EditDeckDialog::EditDeckDialog(QWidget* parent, AppContext& ctx, const Deck& deck,
                               const std::vector<DeckArchetype>& archetypes)
    : QDialog(parent), ctx_(ctx), original_(deck), archetypes_(archetypes) {
    setWindowTitle(QStringLiteral("Edit Deck"));
    resize(480, 280);
    auto* root = new QVBoxLayout(this);
    name_ = new QLineEdit(qstr(deck.name), this);
    archetype_ = new QComboBox(this);
    QStringList names;
    int selected = 0;
    for (std::size_t i = 0; i < archetypes_.size(); ++i) {
        names.append(qstr(archetypes_[i].name));
        if (archetypes_[i].id == deck.archetypeId) selected = static_cast<int>(i);
    }
    archetype_->addItems(names);
    if (!names.isEmpty()) archetype_->setCurrentIndex(selected);
    variant_ = new QLineEdit(qstr(deck.variant), this);
    note_ = new QTextEdit(qstr(deck.variantNote), this);
    note_->setFixedHeight(60);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Name:"), name_);
    form->addRow(QStringLiteral("Archetype:"), archetype_);
    form->addRow(QStringLiteral("Variante:"), variant_);
    form->addRow(QStringLiteral("Variante Note:"), note_);
    root->addLayout(form);

    auto* row = new QHBoxLayout;
    auto* remove = new QPushButton(
        deck.variant.empty() ? QStringLiteral("Delete deck") : QStringLiteral("Delete variante"),
        this);
    row->addWidget(remove);
    row->addStretch(1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    row->addWidget(buttons);
    root->addLayout(row);
    connect(remove, &QPushButton::clicked, this, [this] { onDelete(); });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    name_->setFocus();
}

void EditDeckDialog::onOk() {
    const int archSel = archetype_->currentIndex();
    if (archSel < 0 || static_cast<std::size_t>(archSel) >= archetypes_.size()) {
        showError(this, QStringLiteral("Please select an archetype."),
                  QStringLiteral("Validation Error"));
        return;
    }
    auto result = ctx_.decks.update(original_.id, archetypes_[static_cast<std::size_t>(archSel)].id,
                                    utf8(name_->text()), utf8(variant_->text()),
                                    utf8(note_->toPlainText()));
    if (!result) {
        showError(this, qstr(result.error()));
        return;
    }
    accept();
}

void EditDeckDialog::onDelete() {
    if (!confirmAndDeleteDeckRow(this, ctx_, original_)) return;
    accept();
}

}  // namespace tracker::ui
