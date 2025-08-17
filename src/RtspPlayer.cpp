#include "RtspPlayer.h"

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
    m_player->setVideoOutput(videoWidget);
    m_player->setSource(QUrl(url));
    m_player->play();
    emit logEvent("RTSP stream requested: " + url);
}

void RtspPlayer::handleError(QMediaPlayer::Error error, const QString &errorString) {
    Q_UNUSED(error);
    emit logEvent("RTSP error: " + errorString);
}

void RtspPlayer::handleStateChanged(QMediaPlayer::PlaybackState state) {
    if (state == QMediaPlayer::PlayingState) {
        emit logEvent("RTSP stream is playing.");
    } else if (state == QMediaPlayer::StoppedState) {
        emit logEvent("RTSP stream stopped.");
    } else if (state == QMediaPlayer::PausedState) {
        emit logEvent("RTSP stream paused.");
    }
}
