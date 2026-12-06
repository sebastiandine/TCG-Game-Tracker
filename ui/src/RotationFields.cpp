#include "tracker/ui/RotationFields.hpp"

#include "tracker/domain/Rotation.hpp"
#include "tracker/ui/UiText.hpp"

#include <ctime>

namespace tracker::ui {

void currentYearMonth(int& year, int& month) {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    year = local.tm_year + 1900;
    month = local.tm_mon + 1;
}

QString monthLabel(int month) {
    static const char* kMonths[] = {
        "January", "February", "March",     "April",   "May",      "June",
        "July",    "August",   "September", "October", "November", "December",
    };
    if (month < 1 || month > 12) return QStringLiteral("?");
    return QString::fromUtf8(kMonths[month - 1]);
}

QComboBox* makeMonthChoice(QWidget* parent, int month) {
    auto* choice = new QComboBox(parent);
    QStringList months;
    for (int i = 1; i <= 12; ++i) months.append(monthLabel(i));
    choice->addItems(months);
    const int index = (month >= 1 && month <= 12) ? month - 1 : 0;
    choice->setCurrentIndex(index);
    return choice;
}

QSpinBox* makeYearSpin(QWidget* parent, int year) {
    auto* spin = new QSpinBox(parent);
    spin->setRange(1990, 2100);
    spin->setValue(year);
    spin->setFixedWidth(80);
    return spin;
}

bool confirmOlderRotation(QWidget* parent, FormatService& formats,
                          std::int64_t formatId, std::int64_t rotationId,
                          const QString& prompt) {
    if (rotationId == 0) return true;
    auto listed = formats.listRotations(formatId);
    if (!listed) {
        showError(parent, qstr(listed.error()));
        return false;
    }
    const auto latest = latestRotation(listed.value());
    if (!latest || latest->id == rotationId) return true;

    QString name;
    for (const auto& rotation : listed.value()) {
        if (rotation.id == rotationId) {
            name = qstr(rotation.name);
            break;
        }
    }
    const QString message = QStringLiteral("The active rotation \"%1\" is an older rotation. %2")
                                .arg(name, prompt);
    return confirmYes(parent, message, QStringLiteral("Older rotation"));
}

}  // namespace tracker::ui
