#pragma once

#include "tracker/domain/Rotation.hpp"
#include "tracker/services/FormatService.hpp"

#include <QDialog>

#include <cstdint>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;

namespace tracker::ui {

class CreateRotationDialog : public QDialog {
public:
    CreateRotationDialog(QWidget* parent, FormatService& formats, std::int64_t formatId,
                         int startYear, int startMonth);
    CreateRotationDialog(QWidget* parent, FormatService& formats, const Rotation& existing);

    [[nodiscard]] const Rotation& createdRotation() const noexcept { return created_; }

private:
    void build(const QString& name, int startYear, int startMonth, int endYear,
               int endMonth, bool endUnknown);
    void onOk();

    FormatService& formats_;
    std::int64_t formatId_{0};
    std::int64_t rotationId_{0};
    bool editing_{false};
    Rotation created_;

    QLineEdit* name_{nullptr};
    QComboBox* startMonth_{nullptr};
    QSpinBox* startYear_{nullptr};
    QComboBox* endMonth_{nullptr};
    QSpinBox* endYear_{nullptr};
    QCheckBox* endUnknown_{nullptr};
};

}  // namespace tracker::ui
