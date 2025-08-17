#include "RtspPlayer.h"
#include <QVideoWidget>
#include <QMediaPlayer>
#include <QUrl>

RtspPlayer::RtspPlayer(QObject *parent) : QObject(parent) {
    m_video = new QVideoWidget();
    m_player = new QMediaPlayer();
    m_player->setVideoOutput(m_video);
}

QWidget* RtspPlayer::videoWidget() const { return m_video; }

void RtspPlayer::play(const QString &rtspUrl) {
    m_player->setSource(QUrl(rtspUrl));
    m_player->play();
}

void RtspPlayer::stop() {
    m_player->stop();
}
