#include <QApplication>

#include "ApplicationController.h"
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setApplicationName("OneSpace");
    application.setOrganizationName("OneSpace Team");

    ApplicationController controller;
    MainWindow window(controller);
    window.show();

    return application.exec();
}
