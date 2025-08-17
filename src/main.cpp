#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Qt RTSP & ONVIF Browser");
    QApplication::setOrganizationName("Personal Use");

    MainWindow w;
    w.resize(1080, 720);
    w.show();
    return app.exec();
}
