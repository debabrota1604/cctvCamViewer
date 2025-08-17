#pragma once
#include <QMainWindow>
#include <QLineEdit>
#include <QPushButton>
#include <QVideoWidget>
#include <QGridLayout>
#include <QTextEdit>
#include <QSlider>
#include "RtspPlayer.h"
#include "PtzController.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onConnectClicked();
    void onPtzUp();
    void onPtzDown();
    void onPtzLeft();
    void onPtzRight();
    void onPtzZoomIn();
    void onPtzZoomOut();
    void onPtzStop();
    void loadCredentialsFromFile();
    void logMessage(const QString &msg);
    bool isCameraReachable(const QString &ip, quint16 port, int timeoutMs);

private:
    // Connection inputs
    QLineEdit *m_ipEdit{nullptr};
    QLineEdit *m_portEdit{nullptr};
    QLineEdit *m_userEdit{nullptr};
    QLineEdit *m_passEdit{nullptr};
    QLineEdit *m_pathEdit{nullptr};
    QLineEdit *m_profileTokenEdit{nullptr};
    QPushButton *m_connectBtn{nullptr};

    // Video + PTZ
    QVideoWidget *m_videoWidget{nullptr};
    RtspPlayer *m_rtspPlayer{nullptr};
    PtzController *m_ptzController{nullptr};

    // PTZ speed slider
    QSlider *m_speedSlider{nullptr};

    // Logs
    QTextEdit *m_logArea{nullptr};
};
