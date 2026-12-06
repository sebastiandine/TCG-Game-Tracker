#include "tracker/ui/CreateRotationDialog.hpp"

#include "tracker/ui/RotationFields.hpp"
#include "tracker/ui/UiText.hpp"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace tracker::ui {

CreateRotationDialog::CreateRotationDialog(QWidget* parent, FormatService& formats,
                                           std::int64_t formatId, int startYear,
                                           int startMonth)
    : QDialog(parent), formats_(formats), formatId_(formatId) {
    setWindowTitle(QStringLiteral("New Rotation"));
    build(QString(), startYear, startMonth, startYear, startMonth, false);
}

CreateRotationDialog::CreateRotationDialog(QWidget* parent, FormatService& formats,
                                           const Rotation& existing)
    : QDialog(parent),
      formats_(formats),
      formatId_(existing.formatId),
      rotationId_(existing.id),
      editing_(true) {
    setWindowTitle(QStringLiteral("Edit Rotation"));
    const bool unknown = !existing.endYear || !existing.endMonth;
    build(qstr(existing.name), existing.startYear, existing.startMonth,
          existing.endYear.value_or(existing.startYear),
          existing.endMonth.value_or(existing.startMonth), unknown);
}

void CreateRotationDialog::build(const QString& name, int startYear, int startMonth,
                                 int endYear, int endMonth, bool endUnknown) {
    auto* root = new QVBoxLayout(this);
    name_ = new QLineEdit(name, this);
    startMonth_ = makeMonthChoice(this, startMonth);
    startYear_ = makeYearSpin(this, startYear);
    endMonth_ = makeMonthChoice(this, endMonth);
    endYear_ = makeYearSpin(this, endYear);
    endUnknown_ = new QCheckBox(QStringLiteral("End unknown"), this);
    endUnknown_->setChecked(endUnknown);
    endMonth_->setEnabled(!endUnknown);
    endYear_->setEnabled(!endUnknown);

    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Rotation name:"), name_);
    auto* startRow = new QHBoxLayout;
    startRow->addWidget(startMonth_, 1);
    startRow->addWidget(startYear_);
    auto* endRow = new QHBoxLayout;
    endRow->addWidget(endMonth_, 1);
    endRow->addWidget(endYear_);
    form->addRow(QStringLiteral("Start:"), startRow);
    form->addRow(QStringLiteral("End:"), endRow);
    root->addLayout(form);
    root->addWidget(endUnknown_);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(endUnknown_, &QCheckBox::toggled, this, [this](bool unknown) {
        endMonth_->setEnabled(!unknown);
        endYear_->setEnabled(!unknown);
    });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { onOk(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    name_->setFocus();
}

void CreateRotationDialog::onOk() {
    const int startMonth = startMonth_->currentIndex() + 1;
    std::optional<int> endYear;
    std::optional<int> endMonth;
    if (!endUnknown_->isChecked()) {
        endYear = endYear_->value();
        endMonth = endMonth_->currentIndex() + 1;
    }
    auto result = editing_
        ? formats_.updateRotation(formatId_, rotationId_, utf8(name_->text()),
                                  startYear_->value(), startMonth, endYear, endMonth)
        : formats_.createRotation(formatId_, utf8(name_->text()), startYear_->value(),
                                  startMonth, endYear, endMonth);
    if (!result) {
        showError(this, qstr(result.error()));
        return;
    }
    created_ = std::move(result.value());
    accept();
}

}  // namespace tracker::ui
