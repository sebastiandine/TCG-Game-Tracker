#pragma once

#include "tracker/domain/Format.hpp"
#include "tracker/domain/Rotation.hpp"
#include "tracker/services/FormatService.hpp"

#include <QDialog>

#include <cstdint>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;
class QWidget;

namespace tracker::ui {

class CreateFormatDialog : public QDialog {
public:
    CreateFormatDialog(QWidget* parent, FormatService& formats, std::int64_t gameId);

    [[nodiscard]] const Format& createdFormat() const noexcept { return created_; }
    [[nodiscard]] const Rotation& createdRotation() const noexcept { return createdRotation_; }

private:
    void onOk();

    FormatService& formats_;
    std::int64_t gameId_;
    Format created_;
    Rotation createdRotation_;

    QLineEdit* name_{nullptr};
    QCheckBox* rotating_{nullptr};
    QWidget* rotationPanel_{nullptr};
    QLineEdit* rotationName_{nullptr};
    QComboBox* startMonth_{nullptr};
    QSpinBox* startYear_{nullptr};
    QComboBox* endMonth_{nullptr};
    QSpinBox* endYear_{nullptr};
    QCheckBox* endUnknown_{nullptr};
};

}  // namespace tracker::ui
