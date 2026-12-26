#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QSettings>

#include "gui/MainWindow.h"

namespace {

QPalette makeDarkPalette()
{
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#070b14")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#e2e8f0")));
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#0b1324")));
    palette.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#101b31")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#e2e8f0")));
    palette.setColor(QPalette::Button, QColor(QStringLiteral("#101b31")));
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#e2e8f0")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#0ea5e9")));
    palette.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#f8fafc")));
    palette.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#0f172a")));
    palette.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#e2e8f0")));
    palette.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#64748b")));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(QStringLiteral("#64748b")));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(QStringLiteral("#64748b")));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(QStringLiteral("#64748b")));
    return palette;
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Barsy"));
    QApplication::setOrganizationName(QStringLiteral("Barsy"));
    QSettings::setDefaultFormat(QSettings::IniFormat);

    QApplication::setStyle(QStringLiteral("Fusion"));
    QApplication::setFont(QFont(QStringLiteral("Segoe UI"), 10));
    QApplication::setPalette(makeDarkPalette());

    MainWindow window;
    window.show();

    return app.exec();
}
