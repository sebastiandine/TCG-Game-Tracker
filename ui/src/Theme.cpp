#include "tracker/ui/Theme.hpp"

#include <QApplication>
#include <QGuiApplication>
#include <QPainter>
#include <QPalette>
#include <QStyleHints>
#include <QSvgRenderer>

namespace tracker::ui {
namespace {

// VscAdd SVG from vscode-codicons (MIT). @FILL@ is replaced at raster time.
const char* const kSvgAdd = R"SVG(<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16">
  <path fill="@FILL@" d="M8 1.5C8 1.22386 7.77614 1 7.5 1C7.22386 1 7 1.22386 7 1.5V7H1.5C1.22386 7 1 7.22386 1 7.5C1 7.77614 1.22386 8 1.5 8H7V13.5C7 13.7761 7.22386 14 7.5 14C7.77614 14 8 13.7761 8 13.5V8H13.5C13.7761 8 14 7.77614 14 7.5C14 7.22386 13.7761 7 13.5 7H8V1.5Z"/>
</svg>)SVG";

[[nodiscard]] QPalette lightPalette() {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(0xf4, 0xf5, 0xf7));
    palette.setColor(QPalette::WindowText, QColor(0x1c, 0x1e, 0x21));
    palette.setColor(QPalette::Base, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::AlternateBase, QColor(0xee, 0xf1, 0xf5));
    palette.setColor(QPalette::Text, QColor(0x1c, 0x1e, 0x21));
    palette.setColor(QPalette::Button, QColor(0xe6, 0xe9, 0xee));
    palette.setColor(QPalette::ButtonText, QColor(0x1c, 0x1e, 0x21));
    palette.setColor(QPalette::Highlight, QColor(0x2f, 0x6f, 0xed));
    palette.setColor(QPalette::HighlightedText, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::ToolTipBase, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::ToolTipText, QColor(0x1c, 0x1e, 0x21));
    palette.setColor(QPalette::PlaceholderText, QColor(0x6b, 0x72, 0x80));
    return palette;
}

[[nodiscard]] QPalette darkPalette() {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(0x2b, 0x2d, 0x31));
    palette.setColor(QPalette::WindowText, QColor(0xf2, 0xf3, 0xf5));
    palette.setColor(QPalette::Base, QColor(0x1e, 0x1f, 0x22));
    palette.setColor(QPalette::AlternateBase, QColor(0x32, 0x34, 0x38));
    palette.setColor(QPalette::Text, QColor(0xf2, 0xf3, 0xf5));
    palette.setColor(QPalette::Button, QColor(0x3a, 0x3d, 0x42));
    palette.setColor(QPalette::ButtonText, QColor(0xf2, 0xf3, 0xf5));
    palette.setColor(QPalette::Highlight, QColor(0x3d, 0x7e, 0xf0));
    palette.setColor(QPalette::HighlightedText, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::ToolTipBase, QColor(0x3a, 0x3d, 0x42));
    palette.setColor(QPalette::ToolTipText, QColor(0xf2, 0xf3, 0xf5));
    palette.setColor(QPalette::PlaceholderText, QColor(0xa0, 0xa6, 0xb0));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(0x8b, 0x90, 0x98));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x8b, 0x90, 0x98));
    return palette;
}

}  // namespace

void applyTheme(Theme theme) {
    auto* application = qobject_cast<QApplication*>(QApplication::instance());
    if (application == nullptr) return;
    const bool dark = theme == Theme::Dark;
    QGuiApplication::styleHints()->setColorScheme(
        dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    application->setPalette(dark ? darkPalette() : lightPalette());
}

QIcon addIcon(const QColor& fill) {
    QString svg = QString::fromUtf8(kSvgAdd);
    svg.replace(QStringLiteral("@FILL@"), fill.name(QColor::HexRgb));
    QSvgRenderer renderer(svg.toUtf8());
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    renderer.render(&painter);
    return QIcon(pixmap);
}

QColor dashboardPositive(Theme theme) {
    return theme == Theme::Dark ? QColor(129, 199, 132) : QColor(46, 125, 50);
}

QColor dashboardNegative(Theme theme) {
    return theme == Theme::Dark ? QColor(239, 154, 154) : QColor(198, 40, 40);
}

QColor dashboardMuted(Theme theme) {
    return theme == Theme::Dark ? QColor(170, 170, 170) : QColor(96, 96, 96);
}

QColor dashboardCardFill(Theme theme) {
    if (theme == Theme::Dark) {
        return QApplication::palette().color(QPalette::Base);
    }
    return QColor(242, 242, 242);
}

QColor dashboardWinPctAccent(Theme theme, bool hasPct, double pct) {
    if (!hasPct) return dashboardMuted(theme);
    return pct >= 50.0 ? dashboardPositive(theme) : dashboardNegative(theme);
}

}  // namespace tracker::ui
