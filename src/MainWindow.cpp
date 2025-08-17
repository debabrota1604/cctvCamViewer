#include "MainWindow.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QUrl>
#include <QWidget>
#include <QGridLayout>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_rtspPlayer(new RtspPlayer(this)),
    m_ptzController(new PtzController(this))
{
    QWidget *central = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(central);

    // --- Connection Form ---
    QFormLayout *form = new QFormLayout;

    m_ipEdit = new QLineEdit("192.168.0.213");
    m_portEdit = new QLineEdit("554");
    m_userEdit = new QLineEdit;
    m_passEdit = new QLineEdit;
    m_passEdit->setEchoMode(QLineEdit::Password);
    m_pathEdit = new QLineEdit("stream1");

    form->addRow("IP Address:", m_ipEdit);
    form->addRow("Port:", m_portEdit);
    form->addRow("Username:", m_userEdit);
    form->addRow("Password:", m_passEdit);
    form->addRow("Stream Path:", m_pathEdit);

    m_connectBtn = new QPushButton("Connect");
    form->addRow(m_connectBtn);

    m_videoWidget = new QVideoWidget;

    layout->addLayout(form);
    layout->addWidget(m_videoWidget);

    // --- PTZ Controls ---
    QGridLayout *ptzLayout = new QGridLayout;

    QPushButton *btnUp = new QPushButton("↑");
    QPushButton *btnDown = new QPushButton("↓");
    QPushButton *btnLeft = new QPushButton("←");
    QPushButton *btnRight = new QPushButton("→");
    QPushButton *btnZoomIn = new QPushButton("+");
    QPushButton *btnZoomOut = new QPushButton("-");

    ptzLayout->addWidget(btnUp, 0, 1);
    ptzLayout->addWidget(btnLeft, 1, 0);
    ptzLayout->addWidget(btnRight, 1, 2);
    ptzLayout->addWidget(btnDown, 2, 1);
    ptzLayout->addWidget(btnZoomIn, 0, 3);
    ptzLayout->addWidget(btnZoomOut, 2, 3);

    layout->addLayout(ptzLayout);

    // --- Log Section ---
    m_logArea = new QTextEdit;
    m_logArea->setReadOnly(true);
    m_logArea->setMinimumHeight(100);
    layout->addWidget(m_logArea);

    connect(m_rtspPlayer, &RtspPlayer::logEvent,
            this, &MainWindow::logMessage);
    connect(m_ptzController, &PtzController::logEvent,
            this, &MainWindow::logMessage);

    setCentralWidget(central);

    // --- Connect Signals ---
    connect(m_connectBtn, &QPushButton::clicked,
            this, &MainWindow::onConnectClicked);

    connect(btnUp, &QPushButton::clicked, this, &MainWindow::onPtzUp);
    connect(btnDown, &QPushButton::clicked, this, &MainWindow::onPtzDown);
    connect(btnLeft, &QPushButton::clicked, this, &MainWindow::onPtzLeft);
    connect(btnRight, &QPushButton::clicked, this, &MainWindow::onPtzRight);
    connect(btnZoomIn, &QPushButton::clicked, this, &MainWindow::onPtzZoomIn);
    connect(btnZoomOut, &QPushButton::clicked, this, &MainWindow::onPtzZoomOut);

    logMessage("Application started.");
}

void MainWindow::onConnectClicked() {
    QString ip = m_ipEdit->text();
    QString port = m_portEdit->text();
    QString user = m_userEdit->text();
    QString pass = m_passEdit->text();
    QString path = m_pathEdit->text();

    QString encodedUser = QString::fromUtf8(QUrl::toPercentEncoding(user));
    QString encodedPass = QString::fromUtf8(QUrl::toPercentEncoding(pass));

    QString rtspUrl = QString("rtsp://%1:%2@%3:%4/%5")
                          .arg(encodedUser)
                          .arg(encodedPass)
                          .arg(ip)
                          .arg(port)
                          .arg(path);

    logMessage("Connecting to RTSP stream: " + rtspUrl);

    m_rtspPlayer->playStream(rtspUrl, m_videoWidget);

    QString onvifUrl = QString("http://%1:%2/onvif/device_service")
                           .arg(ip).arg(port);
    m_ptzController->connectToCamera(onvifUrl, user, pass);

    logMessage("ONVIF PTZ client initialized for " + onvifUrl);
}

// --- PTZ Slots ---
void MainWindow::onPtzUp()    { m_ptzController->moveUp(); logMessage("PTZ Up command sent."); }
void MainWindow::onPtzDown()  { m_ptzController->moveDown(); logMessage("PTZ Down command sent."); }
void MainWindow::onPtzLeft()  { m_ptzController->moveLeft(); logMessage("PTZ Left command sent."); }
void MainWindow::onPtzRight() { m_ptzController->moveRight(); logMessage("PTZ Right command sent."); }
void MainWindow::onPtzZoomIn(){ m_ptzController->zoomIn(); logMessage("PTZ Zoom In command sent."); }
void MainWindow::onPtzZoomOut(){ m_ptzController->zoomOut(); logMessage("PTZ Zoom Out command sent."); }

// --- Logging helper ---
void MainWindow::logMessage(const QString &msg) {
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    m_logArea->append("[" + timestamp + "] " + msg);
}
