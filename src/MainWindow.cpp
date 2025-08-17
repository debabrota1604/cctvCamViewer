#include "mainwindow.h"
#include "RtspPlayer.h"
#include "PtzController.h"

#include <QWidget>
#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QGroupBox>
#include <QSlider>
#include <QCheckBox>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *grid = new QGridLayout(central);

    m_player = new RtspPlayer(this);
    grid->addWidget(m_player->videoWidget(), 0, 0, 1, 4);

    // Connection bar
    m_rtspUrlEdit = new QLineEdit("rtsp://user:pass@192.168.1.10:554/stream1", this);
    m_onvifHostEdit = new QLineEdit("http://192.168.1.10:2020", this); // Media/PTZ service base or device service URL
    m_userEdit = new QLineEdit("user", this);
    m_passEdit = new QLineEdit("pass", this);
    m_passEdit->setEchoMode(QLineEdit::Password);

    m_connectBtn = new QPushButton("Connect", this);
    m_stopBtn = new QPushButton("Stop", this);

    grid->addWidget(new QLabel("RTSP:"), 1, 0);
    grid->addWidget(m_rtspUrlEdit, 1, 1, 1, 3);
    grid->addWidget(new QLabel("ONVIF Host:"), 2, 0);
    grid->addWidget(m_onvifHostEdit, 2, 1, 1, 3);
    grid->addWidget(new QLabel("User:"), 3, 0);
    grid->addWidget(m_userEdit, 3, 1);
    grid->addWidget(new QLabel("Pass:"), 3, 2);
    grid->addWidget(m_passEdit, 3, 3);

    grid->addWidget(m_connectBtn, 4, 0);
    grid->addWidget(m_stopBtn, 4, 1);

    // PTZ controls
    auto *ptzBox = new QGroupBox("PTZ Controls", this);
    auto *ptzLayout = new QGridLayout(ptzBox);

    auto *btnUp = new QPushButton("▲", ptzBox);
    auto *btnDown = new QPushButton("▼", ptzBox);
    auto *btnLeft = new QPushButton("◀", ptzBox);
    auto *btnRight = new QPushButton("▶", ptzBox);
    auto *btnZoomIn = new QPushButton("Zoom +", ptzBox);
    auto *btnZoomOut = new QPushButton("Zoom -", ptzBox);

    m_speedSlider = new QSlider(Qt::Horizontal, ptzBox);
    m_speedSlider->setRange(1, 100);
    m_speedSlider->setValue(40);

    ptzLayout->addWidget(btnUp, 0, 1);
    ptzLayout->addWidget(btnLeft, 1, 0);
    ptzLayout->addWidget(btnRight, 1, 2);
    ptzLayout->addWidget(btnDown, 2, 1);
    ptzLayout->addWidget(btnZoomIn, 0, 3);
    ptzLayout->addWidget(btnZoomOut, 2, 3);
    ptzLayout->addWidget(new QLabel("Speed"), 3, 0);
    ptzLayout->addWidget(m_speedSlider, 3, 1, 1, 3);

    grid->addWidget(ptzBox, 5, 0, 1, 2);

    // Presets
    auto *presetBox = new QGroupBox("Presets", this);
    auto *presetLayout = new QGridLayout(presetBox);
    m_profileBox = new QComboBox(presetBox);
    m_presetName = new QLineEdit("Preset1", presetBox);
    auto *btnSet = new QPushButton("Set Preset", presetBox);
    auto *btnGoto = new QPushButton("Goto Preset", presetBox);

    presetLayout->addWidget(new QLabel("Profile:"), 0, 0);
    presetLayout->addWidget(m_profileBox, 0, 1, 1, 3);
    presetLayout->addWidget(new QLabel("Name:"), 1, 0);
    presetLayout->addWidget(m_presetName, 1, 1);
    presetLayout->addWidget(btnSet, 1, 2);
    presetLayout->addWidget(btnGoto, 1, 3);

    grid->addWidget(presetBox, 5, 2, 1, 2);

    m_status = new QLabel("Idle", this);
    grid->addWidget(m_status, 6, 0, 1, 4);

    // PTZ wiring
    m_ptz = new PtzController(this);

    connect(m_connectBtn, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::onStopClicked);

    connect(btnUp, &QPushButton::pressed, this, &MainWindow::onPtzUp);
    connect(btnDown, &QPushButton::pressed, this, &MainWindow::onPtzDown);
    connect(btnLeft, &QPushButton::pressed, this, &MainWindow::onPtzLeft);
    connect(btnRight, &QPushButton::pressed, this, &MainWindow::onPtzRight);
    connect(btnZoomIn, &QPushButton::pressed, this, &MainWindow::onZoomIn);
    connect(btnZoomOut, &QPushButton::pressed, this, &MainWindow::onZoomOut);

    // Stop movement on release
    auto stopWhenReleased = [this](QPushButton *b){ connect(b, &QPushButton::released, this, &MainWindow::onStopClicked); };
    stopWhenReleased(btnUp); stopWhenReleased(btnDown); stopWhenReleased(btnLeft); stopWhenReleased(btnRight);
    stopWhenReleased(btnZoomIn); stopWhenReleased(btnZoomOut);

    connect(btnSet, &QPushButton::clicked, this, &MainWindow::onPresetSet);
    connect(btnGoto, &QPushButton::clicked, this, &MainWindow::onPresetGoto);
}

void MainWindow::onConnectClicked() {
    const auto rtsp = m_rtspUrlEdit->text().trimmed();
    const auto host = m_onvifHostEdit->text().trimmed();
    const auto user = m_userEdit->text().trimmed();
    const auto pass = m_passEdit->text();

    if (rtsp.isEmpty() || host.isEmpty()) {
        QMessageBox::warning(this, "Missing", "Please enter RTSP URL and ONVIF host/service URL.");
        return;
    }

    m_player->play(rtsp);
    m_status->setText("Connecting stream…");

    m_ptz->setCredentials(user, pass);
    m_ptz->setDeviceAddress(host);

    // Query media profiles to populate the combo
    m_profileBox->clear();
    const auto profiles = m_ptz->getProfiles();
    for (const auto &p : profiles)
        m_profileBox->addItem(p.friendlyName, p.token);

    m_status->setText("Connected");
}

void MainWindow::onStopClicked() {
    m_ptz->stop();
}

void MainWindow::onPtzUp()    { m_ptz->continuousMove(0.0, + m_speedSlider->value()/100.0, 0.0); }
void MainWindow::onPtzDown()  { m_ptz->continuousMove(0.0, -m_speedSlider->value()/100.0, 0.0); }
void MainWindow::onPtzLeft()  { m_ptz->continuousMove(-m_speedSlider->value()/100.0, 0.0, 0.0); }
void MainWindow::onPtzRight() { m_ptz->continuousMove(+m_speedSlider->value()/100.0, 0.0, 0.0); }
void MainWindow::onZoomIn()   { m_ptz->continuousMove(0.0, 0.0, +m_speedSlider->value()/100.0); }
void MainWindow::onZoomOut()  { m_ptz->continuousMove(0.0, 0.0, -m_speedSlider->value()/100.0); }

void MainWindow::onPresetSet() {
    const auto name = m_presetName->text().trimmed();
    const auto token = m_profileBox->currentData().toString();
    m_ptz->setPreset(token, name);
}

void MainWindow::onPresetGoto() {
    const auto token = m_profileBox->currentData().toString();
    const auto name  = m_presetName->text().trimmed();
    m_ptz->gotoPresetByName(token, name);
}
