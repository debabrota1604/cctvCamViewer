#pragma once
#include <QObject>
#include <QPointer>

class QVideoWidget;
class QMediaPlayer;

class RtspPlayer : public QObject {
    Q_OBJECT
public:
    explicit RtspPlayer(QObject *parent=nullptr);
    QWidget* videoWidget() const; // for layout
    void play(const QString &rtspUrl);
    void stop();

private:
    QPointer<QMediaPlayer> m_player;
    QPointer<QVideoWidget> m_video;
};
