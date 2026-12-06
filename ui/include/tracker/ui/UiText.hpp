#pragma once

#include <QMessageBox>
#include <QString>
#include <QWidget>

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace tracker::ui {

[[nodiscard]] inline QString qstr(std::string_view text) {
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

[[nodiscard]] inline std::string utf8(const QString& text) {
    return text.toUtf8().toStdString();
}

[[nodiscard]] inline bool containsCI(std::string_view haystack,
                                     std::string_view needle) {
    if (needle.empty()) return true;
    const auto it = std::search(
        haystack.begin(), haystack.end(), needle.begin(), needle.end(),
        [](char a, char b) {
            return std::tolower(static_cast<unsigned char>(a)) ==
                   std::tolower(static_cast<unsigned char>(b));
        });
    return it != haystack.end();
}

[[nodiscard]] inline bool sameText(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

inline void showError(QWidget* parent, const QString& message,
                      const QString& title = QStringLiteral("Error")) {
    QMessageBox::warning(parent, title, message);
}

inline void showInfo(QWidget* parent, const QString& message,
                     const QString& title) {
    QMessageBox::information(parent, title, message);
}

[[nodiscard]] inline bool confirmYes(QWidget* parent, const QString& message,
                                     const QString& title) {
    return QMessageBox::question(parent, title, message,
                                 QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
}

}  // namespace tracker::ui
