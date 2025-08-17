#pragma once
#include <QMainWindow>
#include <QPointer>

class RtspPlayer;
class PtzController;
class QLineEdit;
class QPushButton;
class QLabel;
class QComboBox;
class QSlider;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onConnectClicked();
    void onStopClicked();
    void onPtzUp();
    void onPtzDown();
    void onPtzLeft();
    void onPtzRight();
    void onZoomIn();
    void onZoomOut();
    void onPresetSet();
    void onPresetGoto();

private:
    QPointer<RtspPlayer> m_player;
    QPointer<PtzController> m_ptz;

    QLineEdit *m_rtspUrlEdit{nullptr};
    QLineEdit *m_onvifHostEdit{nullptr};
    QLineEdit *m_userEdit{nullptr};
    QLineEdit *m_passEdit{nullptr};
    QPushButton *m_connectBtn{nullptr};
    QPushButton *m_stopBtn{nullptr};
    QLabel *m_status{nullptr};
    QComboBox *m_profileBox{nullptr};
    QLineEdit *m_presetName{nullptr};
    QSlider *m_speedSlider{nullptr};
};
