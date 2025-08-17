#include "RtspPlayer.h"
#include <QUrlQuery>

RtspPlayer::RtspPlayer(QObject *parent)
    : QObject(parent),
    m_player(new QMediaPlayer(this))
{
    connect(m_player, &QMediaPlayer::errorOccurred,
            this, &RtspPlayer::handleError);
    connect(m_player, &QMediaPlayer::playbackStateChanged,
            this, &RtspPlayer::handleStateChanged);
}

void RtspPlayer::playStream(const QString &url, QVideoWidget *videoWidget) {
    if (!videoWidget) {
        emit logEvent("No video widget provided.");
        return;
    }
    m_player->setVideoOutput(videoWidget);
    m_player->setSource(QUrl(url));
    m_player->play();
    emit logEvent("RTSP requested: " + url);
}

void RtspPlayer::playStreamComponents(const QString &host, int port,
                                      const QString &username, const QString &password,
                                      const QString &path, QVideoWidget *videoWidget)
{
    if (!videoWidget) { emit logEvent("No video widget provided."); return; }

    // Build QUrl safely
    QUrl url;
    url.setScheme("rtsp");
    url.setHost(host);
    url.setPort(port);

    // ensure path starts with '/'
    QString p = path;
    if (!p.startsWith('/')) p.prepend('/');
    url.setPath(p);

    // set credentials in QUrl (Qt will encode them correctly)
    url.setUserName(username);
    url.setPassword(password);

    m_player->setVideoOutput(videoWidget);
    m_player->setSource(url);
    m_player->play();

    emit logEvent("RTSP requested: " + url.toString(QUrl::FullyEncoded));
}

void RtspPlayer::handleError(QMediaPlayer::Error error, const QString &errorString) {
    Q_UNUSED(error);
    emit logEvent("RTSP error: " + (errorString.isEmpty() ? QStringLiteral("unknown error") : errorString));
}

void RtspPlayer::handleStateChanged(QMediaPlayer::PlaybackState state) {
    switch (state) {
    case QMediaPlayer::PlayingState: emit logEvent("RTSP playing."); break;
    case QMediaPlayer::PausedState:  emit logEvent("RTSP paused.");  break;
    case QMediaPlayer::StoppedState: emit logEvent("RTSP stopped."); break;
    }
}
