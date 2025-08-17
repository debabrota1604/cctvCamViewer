#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QTextStream>
#include <QCoreApplication>
#include <QDateTime>
#include <QWidget>
#include <QLabel>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QUrl>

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
    m_pathEdit = new QLineEdit("stream1");
    m_profileTokenEdit = new QLineEdit("profile_1");

    form->addRow("IP Address:", m_ipEdit);
    form->addRow("Port:", m_portEdit);
    form->addRow("Stream Path:", m_pathEdit);
    form->addRow("PTZ Profile Token:", m_profileTokenEdit);

    m_connectBtn = new QPushButton("Connect");
    form->addRow(m_connectBtn);

    m_videoWidget = new QVideoWidget;

    layout->addLayout(form);
    layout->addWidget(m_videoWidget, /*stretch*/ 1);

    // --- PTZ Controls ---
    QGridLayout *ptzLayout = new QGridLayout;

    auto *btnUp = new QPushButton("\xE2\x86\x91");     // ↑
    auto *btnDown = new QPushButton("\xE2\x86\x93");   // ↓
    auto *btnLeft = new QPushButton("\xE2\x86\x90");   // ←
    auto *btnRight = new QPushButton("\xE2\x86\x92");  // →
    auto *btnZoomIn = new QPushButton("+");
    auto *btnZoomOut = new QPushButton("-");
    auto *btnStop = new QPushButton("Stop");

    ptzLayout->addWidget(btnUp,    0, 1);
    ptzLayout->addWidget(btnLeft,  1, 0);
    ptzLayout->addWidget(btnRight, 1, 2);
    ptzLayout->addWidget(btnDown,  2, 1);
    ptzLayout->addWidget(btnZoomIn,0, 3);
    ptzLayout->addWidget(btnZoomOut,2,3);
    ptzLayout->addWidget(btnStop,  1, 1);

    // Speed slider
    auto *speedRow = new QHBoxLayout;
    m_speedSlider = new QSlider(Qt::Horizontal);
    m_speedSlider->setRange(1, 100);
    m_speedSlider->setValue(50);
    speedRow->addWidget(new QLabel("PTZ Speed:"));
    speedRow->addWidget(m_speedSlider);

    layout->addLayout(ptzLayout);
    layout->addLayout(speedRow);

    // --- Log Section ---
    m_logArea = new QTextEdit;
    m_logArea->setReadOnly(true);
    m_logArea->setMinimumHeight(140);
    layout->addWidget(m_logArea);

    setCentralWidget(central);

    // --- Connect Signals ---
    connect(m_connectBtn, &QPushButton::clicked,
            this, &MainWindow::onConnectClicked);

    // 🔹 Load default credentials from file if present
    loadCredentialsFromFile();

    connect(btnUp,    &QPushButton::clicked, this, &MainWindow::onPtzUp);
    connect(btnDown,  &QPushButton::clicked, this, &MainWindow::onPtzDown);
    connect(btnLeft,  &QPushButton::clicked, this, &MainWindow::onPtzLeft);
    connect(btnRight, &QPushButton::clicked, this, &MainWindow::onPtzRight);
    connect(btnZoomIn,&QPushButton::clicked, this, &MainWindow::onPtzZoomIn);
    connect(btnZoomOut,&QPushButton::clicked, this, &MainWindow::onPtzZoomOut);
    connect(btnStop,  &QPushButton::clicked, this, &MainWindow::onPtzStop);

    // Log relay from subsystems
    connect(m_rtspPlayer, &RtspPlayer::logEvent, this, &MainWindow::logMessage);
    connect(m_ptzController, &PtzController::logEvent, this, &MainWindow::logMessage);

    logMessage("Application started.");
}

bool MainWindow::isCameraReachable(const QString &ip, quint16 port, int timeoutMs = 3000)
{
    QTcpSocket socket;
    socket.connectToHost(ip, port);
    bool connected = socket.waitForConnected(timeoutMs);
    if (!connected) {
        qDebug() << "Camera not reachable at" << ip << "port" << port
                 << "Error:" << socket.errorString();
        logMessage("Camera not reachable at " + ip + ":" + QString::number(port) +
                   " (" + socket.errorString() + ")");
    } else {
        qDebug() << "Camera reachable at" << ip << "port" << port;
        logMessage("Camera reachable at " + ip + ":" + QString::number(port));
        socket.disconnectFromHost();
    }
    return connected;
}

void MainWindow::loadCredentialsFromFile()
{
    QString user, pass;
    QString credPath = "/Users/deb/Documents/qt_proj/DebCctvCamViewer/credentials.txt";

    QFile credFile(credPath);
    if (!credFile.exists()) {
        qDebug() << "Credentials file not found at path:" << QDir(credPath).absolutePath();
    }
    else if (!credFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Failed to open credentials file at:" << QDir(credPath).absolutePath();
    }
    else {
        QTextStream in(&credFile);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (line.startsWith("username="))
                user = line.mid(QString("username=").length());
            else if (line.startsWith("password="))
                pass = line.mid(QString("password=").length());
        }
        credFile.close();
        qDebug() << "Read credentials:" << user << "/" << pass;
        logMessage ("Credentials file found and read at path:" + QDir(credPath).absolutePath());
    }
}

void MainWindow::onConnectClicked() {
    QString ip = m_ipEdit->text().trimmed();
    QString port = m_portEdit->text().trimmed();
    QString path = m_pathEdit->text().trimmed();
    QString profileToken = m_profileTokenEdit->text().trimmed();


    // --- Read credentials from src/credentials.txt ---
    QString user, pass;
    QString credPath = "/Users/deb/Documents/qt_proj/DebCctvCamViewer/credentials.txt";

    QFile credFile(credPath);
    if (!credFile.exists()) {
        qDebug() << "Credentials file not found at path:" << QDir(credPath).absolutePath();
    }
    else if (!credFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Failed to open credentials file at:" << QDir(credPath).absolutePath();
    }
    else {
        QTextStream in(&credFile);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (line.startsWith("username="))
                user = line.mid(QString("username=").length());
            else if (line.startsWith("password="))
                pass = line.mid(QString("password=").length());
        }
        credFile.close();
        qDebug() << "Read credentials:" << user << "/" << pass;
        logMessage ("Credentials file found and read at path:" + QDir(credPath).absolutePath());
    }

    if (!isCameraReachable(ip, port.toUShort())) {
        logMessage("Cannot connect to camera. Please check IP, port, or network.");
        return; // stop trying to connect
    }

    // Build RTSP URL with URL-encoded credentials (handles emails, special chars)
    QString encodedUser = QString::fromUtf8(QUrl::toPercentEncoding(user));
    QString encodedPass = QString::fromUtf8(QUrl::toPercentEncoding(pass));

    QString rtspUrl = QString("rtsp://%1:%2@%3:%4/%5")
                          .arg(encodedUser)
                          .arg(encodedPass)
                          .arg(ip)
                          .arg(port)
                          .arg(path);

    logMessage("Connecting to RTSP: " + rtspUrl);
    m_rtspPlayer->playStreamComponents(ip, port.toInt(), user, pass, path, m_videoWidget);

    // Derive ONVIF PTZ service URL from IP/port; user can change code if needed
    QString onvifUrl = QString("http://%1:%2/onvif/ptz_service").arg(ip, 2020);
    m_ptzController->connectToCamera(onvifUrl, user, pass, profileToken);
    logMessage("ONVIF PTZ client configured: " + onvifUrl + " (ProfileToken=" + profileToken + ")");
}

// --- PTZ Slots ---
void MainWindow::onPtzUp()    { double s = m_speedSlider->value()/100.0; m_ptzController->move(s*0.0, +s, 0.0); }
void MainWindow::onPtzDown()  { double s = m_speedSlider->value()/100.0; m_ptzController->move(0.0, -s, 0.0); }
void MainWindow::onPtzLeft()  { double s = m_speedSlider->value()/100.0; m_ptzController->move(-s, 0.0, 0.0); }
void MainWindow::onPtzRight() { double s = m_speedSlider->value()/100.0; m_ptzController->move(+s, 0.0, 0.0); }
void MainWindow::onPtzZoomIn(){ double s = m_speedSlider->value()/100.0; m_ptzController->move(0.0, 0.0, +s); }
void MainWindow::onPtzZoomOut(){double s = m_speedSlider->value()/100.0; m_ptzController->move(0.0, 0.0, -s); }
void MainWindow::onPtzStop()  { m_ptzController->stop(); }

// --- Logging helper ---
void MainWindow::logMessage(const QString &msg) {
    const QString ts = QDateTime::currentDateTime().toString("hh:mm:ss");
    m_logArea->append("[" + ts + "] " + msg);
}
