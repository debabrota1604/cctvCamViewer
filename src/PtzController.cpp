#include "PtzController.h"
#include <QNetworkRequest>
#include <QUrl>

static QString soapEnvelopeForContinuousMove(const QString &profileToken, double pan, double tilt, double zoom) {
    // Build Velocity XML dynamically (only include elements that are non-zero)
    QString velocity;
    velocity += "<tptz:Velocity>";
    if (pan != 0.0 || tilt != 0.0)
        velocity += QString("<tt:PanTilt x=\"%1\" y=\"%2\"/>").arg(pan, 0, 'f', 3).arg(tilt, 0, 'f', 3);
    if (zoom != 0.0)
        velocity += QString("<tt:Zoom x=\"%1\"/>").arg(zoom, 0, 'f', 3);
    velocity += "</tptz:Velocity>";

    const QString body = QString(
                             "<tptz:ContinuousMove>"
                             "<tptz:ProfileToken>%1</tptz:ProfileToken>"
                             "%2"
                             "</tptz:ContinuousMove>")
                             .arg(profileToken, velocity);

    const QString envelope = QString(
                                 "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                                 "<s:Envelope xmlns:s=\"http://www.w3.org/2003/05/soap-envelope\" "
                                 "xmlns:tt=\"http://www.onvif.org/ver10/schema\" "
                                 "xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">"
                                 "<s:Body>%1</s:Body>"
                                 "</s:Envelope>")
                                 .arg(body);
    return envelope;
}

static QString soapEnvelopeForStop(const QString &profileToken) {
    const QString body = QString(
                             "<tptz:Stop>"
                             "<tptz:ProfileToken>%1</tptz:ProfileToken>"
                             "<tptz:PanTilt>true</tptz:PanTilt>"
                             "<tptz:Zoom>true</tptz:Zoom>"
                             "</tptz:Stop>")
                             .arg(profileToken);

    const QString envelope = QString(
                                 "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                                 "<s:Envelope xmlns:s=\"http://www.w3.org/2003/05/soap-envelope\" "
                                 "xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">"
                                 "<s:Body>%1</s:Body>"
                                 "</s:Envelope>")
                                 .arg(body);
    return envelope;
}

PtzController::PtzController(QObject *parent)
    : QObject(parent),
    m_net(new QNetworkAccessManager(this))
{
    connect(m_net, &QNetworkAccessManager::finished,
            this, &PtzController::handleReply);
}

void PtzController::connectToCamera(const QString &onvifUrl,
                                    const QString &username,
                                    const QString &password,
                                    const QString &profileToken) {
    m_onvifUrl = onvifUrl;
    m_username = username;
    m_password = password;
    m_profileToken = profileToken;
    emit logEvent("PTZ configured: " + m_onvifUrl + ", token=" + m_profileToken);
}

void PtzController::move(double pan, double tilt, double zoom) {
    // Clamp inputs to [-1,1]
    auto clamp = [](double v){ return std::max(-1.0, std::min(1.0, v)); };
    sendContinuousMove(clamp(pan), clamp(tilt), clamp(zoom));
}

void PtzController::stop() {
    sendStop();
}

void PtzController::sendContinuousMove(double pan, double tilt, double zoom) {
    if (m_onvifUrl.isEmpty() || m_profileToken.isEmpty()) {
        emit logEvent("PTZ error: service URL or ProfileToken is empty.");
        return;
    }

    const QString envelope = soapEnvelopeForContinuousMove(m_profileToken, pan, tilt, zoom);

    QNetworkRequest req{ QUrl(m_onvifUrl) };
    req.setHeader(QNetworkRequest::ContentTypeHeader,
                  "application/soap+xml; charset=utf-8; action=\"http://www.onvif.org/ver20/ptz/wsdl/ContinuousMove\"");
    const QByteArray basic = QByteArray(QString("%1:%2").arg(m_username, m_password).toUtf8()).toBase64();
    req.setRawHeader("Authorization", "Basic " + basic);

    m_net->post(req, envelope.toUtf8());
    emit logEvent(QString("PTZ ContinuousMove sent (pan=%1, tilt=%2, zoom=%3)")
                      .arg(pan, 0, 'f', 2).arg(tilt, 0, 'f', 2).arg(zoom, 0, 'f', 2));
}

void PtzController::sendStop() {
    if (m_onvifUrl.isEmpty() || m_profileToken.isEmpty()) {
        emit logEvent("PTZ error: service URL or ProfileToken is empty.");
        return;
    }

    const QString envelope = soapEnvelopeForStop(m_profileToken);

    QNetworkRequest req{ QUrl(m_onvifUrl) };
    req.setHeader(QNetworkRequest::ContentTypeHeader,
                  "application/soap+xml; charset=utf-8; action=\"http://www.onvif.org/ver20/ptz/wsdl/Stop\"");
    const QByteArray basic = QByteArray(QString("%1:%2").arg(m_username, m_password).toUtf8()).toBase64();
    req.setRawHeader("Authorization", "Basic " + basic);

    m_net->post(req, envelope.toUtf8());
    emit logEvent("PTZ Stop sent.");
}

void PtzController::handleReply(QNetworkReply *reply) {
    if (!reply) return;
    if (reply->error() != QNetworkReply::NoError) {
        emit logEvent("PTZ HTTP error: " + reply->errorString());
    } else {
        const QByteArray payload = reply->readAll();
        // Truncate to avoid flooding the log
        const QString head = QString::fromUtf8(payload.left(300));
        emit logEvent("PTZ response OK: " + head + (payload.size() > 300 ? "..." : ""));
    }
    reply->deleteLater();
}
