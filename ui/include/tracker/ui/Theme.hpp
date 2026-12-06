#pragma once

#include "tracker/domain/Enums.hpp"

#include <QColor>
#include <QIcon>

namespace tracker::ui {

void applyTheme(Theme theme);

[[nodiscard]] QIcon addIcon(const QColor& fill);

[[nodiscard]] QColor dashboardPositive(Theme theme);
[[nodiscard]] QColor dashboardNegative(Theme theme);
[[nodiscard]] QColor dashboardMuted(Theme theme);
[[nodiscard]] QColor dashboardCardFill(Theme theme);
[[nodiscard]] QColor dashboardWinPctAccent(Theme theme, bool hasPct, double pct);

}  // namespace tracker::ui
