#pragma once
#include <QObject>
#include <QVideoWidget>
#include <QMediaPlayer>

class RtspPlayer : public QObject {
    Q_OBJECT
public:
    explicit RtspPlayer(QObject *parent = nullptr);
    void playStream(const QString &url, QVideoWidget *videoWidget);
    void playStreamComponents(const QString &host, int port,
                              const QString &username, const QString &password,
                              const QString &path, QVideoWidget *videoWidget);

signals:
    void logEvent(const QString &msg);

private slots:
    void handleError(QMediaPlayer::Error error, const QString &errorString);
    void handleStateChanged(QMediaPlayer::PlaybackState state);

private:
    QMediaPlayer *m_player{nullptr};
};
