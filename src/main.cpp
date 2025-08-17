#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Qt RTSP + ONVIF PTZ Starter");
    QApplication::setOrganizationName("YourOrg");

    MainWindow w;
    w.resize(1080, 720);
    w.show();
    return app.exec();
}
