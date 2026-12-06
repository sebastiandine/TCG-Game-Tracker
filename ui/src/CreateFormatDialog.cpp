#include "tracker/ui/CreateFormatDialog.hpp"

#include "tracker/ui/RotationFields.hpp"
#include "tracker/ui/UiText.hpp"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace tracker::ui {

CreateFormatDialog::CreateFormatDialog(QWidget* parent, FormatService& formats,
                                       std::int64_t gameId)
    : QDialog(parent), formats_(formats), gameId_(gameId) {
    setWindowTitle(QStringLiteral("Create Format"));
    auto* root = new QVBoxLayout(this);
    name_ = new QLineEdit(this);
    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Format name:"), name_);
    root->addLayout(form);

    rotating_ = new QCheckBox(QStringLiteral("Rotating format"), this);
    root->addWidget(rotating_);

    int year = 2026;
    int month = 1;
    currentYearMonth(year, month);

    rotationPanel_ = new QWidget(this);
    auto* rotation = new QVBoxLayout(rotationPanel_);
    rotation->setContentsMargins(0, 0, 0, 0);
    rotationName_ = new QLineEdit(rotationPanel_);
    startMonth_ = makeMonthChoice(rotationPanel_, month);
    startYear_ = makeYearSpin(rotationPanel_, year);
    endMonth_ = makeMonthChoice(rotationPanel_, month);
    endYear_ = makeYearSpin(rotationPanel_, year);
    endUnknown_ = new QCheckBox(QStringLiteral("End unknown"), rotationPanel_);
    auto* nameRow = new QFormLayout;
    nameRow->addRow(QStringLiteral("Rotation name:"), rotationName_);
    rotation->addLayout(nameRow);
    auto* startRow = new QHBoxLayout;
    startRow->addWidget(startMonth_, 1);
    startRow->addWidget(startYear_);
    auto* endRow = new QHBoxLayout;
    endRow->addWidget(endMonth_, 1);
    endRow->addWidget(endYear_);
    auto* span = new QFormLayout;
    span->addRow(QStringLiteral("Start:"), startRow);
    span->addRow(QStringLiteral("End:"), endRow);
    rotation->addLayout(span);
    rotation->addWidget(endUnknown_);
    root->addWidget(rotationPanel_);
    rotationPanel_->hide();

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(rotating_, &QCheckBox::toggled, this, [this](bool show) {
        rotationPanel_->setVisible(show);
        adjustSize();
    });
    connect(endUnknown_, &QCheckBox::toggled, this, [this](bool unknown) {
        endMonth_->setEnabled(!unknown);
        endYear_->setEnabled(!unknown);
    });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    name_->setFocus();
}

void CreateFormatDialog::onOk() {
    const std::string name = utf8(name_->text());
    if (rotating_->isChecked()) {
        std::optional<int> endYear;
        std::optional<int> endMonth;
        if (!endUnknown_->isChecked()) {
            endYear = endYear_->value();
            endMonth = endMonth_->currentIndex() + 1;
        }
        auto result = formats_.createRotating(
            gameId_, name, utf8(rotationName_->text()),
            startYear_->value(), startMonth_->currentIndex() + 1, endYear, endMonth);
        if (!result) {
            showError(this, qstr(result.error()));
            return;
        }
        created_ = std::move(result.value().format);
        createdRotation_ = std::move(result.value().rotation);
    } else {
        auto result = formats_.create(gameId_, name);
        if (!result) {
            showError(this, qstr(result.error()));
            return;
        }
        created_ = std::move(result.value());
        createdRotation_ = {};
    }
    accept();
}

}  // namespace tracker::ui
