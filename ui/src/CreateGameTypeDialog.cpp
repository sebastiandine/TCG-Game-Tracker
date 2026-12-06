#include "tracker/ui/CreateGameTypeDialog.hpp"

#include "tracker/domain/Enums.hpp"
#include "tracker/ui/UiText.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace tracker::ui {

CreateGameTypeDialog::CreateGameTypeDialog(QWidget* parent, GameTypeService& gameTypes,
                                           std::int64_t gameId)
    : QDialog(parent), gameTypes_(gameTypes), gameId_(gameId) {
    setWindowTitle(QStringLiteral("Create Game Type"));
    resize(400, 220);
    auto* root = new QVBoxLayout(this);
    name_ = new QLineEdit(this);
    comp_ = new QComboBox(this);
    comp_->addItems({QStringLiteral("Competitive"), QStringLiteral("Non-Competitive")});
    medium_ = new QComboBox(this);
    medium_->addItems({QStringLiteral("Paper"), QStringLiteral("Online")});
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Type name:"), name_);
    form->addRow(QStringLiteral("Competitiveness:"), comp_);
    form->addRow(QStringLiteral("Medium:"), medium_);
    root->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    name_->setFocus();
}

void CreateGameTypeDialog::onOk() {
    const auto comp = comp_->currentIndex() == 0 ? Competitiveness::Competitive
                                                  : Competitiveness::NonCompetitive;
    const auto medium = medium_->currentIndex() == 0 ? PlayMedium::Paper : PlayMedium::Online;
    auto result = gameTypes_.create(gameId_, utf8(name_->text()), comp, medium);
    if (!result) {
        showError(this, qstr(result.error()));
        return;
    }
    accept();
}

}  // namespace tracker::ui
