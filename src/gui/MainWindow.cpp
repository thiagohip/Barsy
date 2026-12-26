#include "gui/MainWindow.h"

#include <QFont>
#include <QLabel>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Barsy"));
    resize(1200, 800);
    setMinimumSize(800, 600);

    auto* centralWidget = new QWidget(this);
    auto* layout = new QVBoxLayout(centralWidget);

    auto* placeholder = new QLabel(QStringLiteral("Barsy"), centralWidget);
    placeholder->setAlignment(Qt::AlignCenter);

    QFont font = placeholder->font();
    font.setPointSize(24);
    font.setBold(true);
    placeholder->setFont(font);

    layout->addWidget(placeholder);
    setCentralWidget(centralWidget);
    statusBar()->showMessage(QStringLiteral("Pronto"));
}
