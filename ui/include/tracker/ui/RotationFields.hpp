#pragma once

#include "tracker/services/FormatService.hpp"

#include <QComboBox>
#include <QSpinBox>
#include <QString>
#include <QWidget>

#include <cstdint>

namespace tracker::ui {

void currentYearMonth(int& year, int& month);

[[nodiscard]] QString monthLabel(int month);

[[nodiscard]] QComboBox* makeMonthChoice(QWidget* parent, int month);

[[nodiscard]] QSpinBox* makeYearSpin(QWidget* parent, int year);

// True when recording may continue. A non-latest rotation asks first.
[[nodiscard]] bool confirmOlderRotation(QWidget* parent, FormatService& formats,
                                        std::int64_t formatId,
                                        std::int64_t rotationId,
                                        const QString& prompt);

}  // namespace tracker::ui
