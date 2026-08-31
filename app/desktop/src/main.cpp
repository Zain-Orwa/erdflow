// ERDFlow — Desktop entry point
//
// ADR-003: Qt 6 Widgets. Everything Qt-specific stops at this layer; the
// application and domain libraries below it link no Qt at all.

#include <QApplication>

#include "MainWindow.hpp"

int main(int argc, char** argv) {
    QApplication application(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("ERDFlow"));
    QCoreApplication::setApplicationName(QStringLiteral("ERDFlow"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    erdflow::desktop::MainWindow window;
    window.show();

    return QApplication::exec();
}
