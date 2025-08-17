#pragma once
#include <QMainWindow>
#include <QLineEdit>
#include <QPushButton>
#include <QVideoWidget>
#include <QGridLayout>
#include <QTextEdit>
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

    void logMessage(const QString &msg);   // 🔹 logging helper

private:
    QLineEdit *m_ipEdit;
    QLineEdit *m_portEdit;
    QLineEdit *m_userEdit;
    QLineEdit *m_passEdit;
    QLineEdit *m_pathEdit;
    QPushButton *m_connectBtn;
    QVideoWidget *m_videoWidget;
    QTextEdit *m_logArea;   // 🔹 new log section

    RtspPlayer *m_rtspPlayer;
    PtzController *m_ptzController;
};
