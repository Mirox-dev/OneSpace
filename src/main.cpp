#include <QApplication>

#include "ApplicationController.h"
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    const bool demo = application.arguments().contains("--demo");
    application.setApplicationName(demo ? "OneSpace Demo" : "OneSpace");
    application.setOrganizationName("OneSpace Team");

    ApplicationController controller;
    MainWindow window(controller);
    if (demo) window.setWindowTitle(QStringLiteral("OneSpace · Тестовый профиль"));
    window.show();

    return application.exec();
}
