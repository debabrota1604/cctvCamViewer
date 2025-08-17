#include "PtzController.h"
#include <QDomDocument>
#include <QEventLoop>
#include <QTimer>

PtzController::PtzController(QObject *parent) : OnvifClient(parent) {}

QString PtzController::ensureProfileToken(const QString &token) {
    if (!token.isEmpty()) return token;
    auto profiles = getProfiles();
    return profiles.isEmpty() ? QString() : profiles.first().token;
}

void PtzController::continuousMove(double x, double y, double z, const QString &profileToken) {
    ensureCapabilities();
    const QString token = ensureProfileToken(profileToken);
    if (token.isEmpty() || ptzServiceUrl().isEmpty()) return;

    QByteArray body;
    body += "<tptz:ContinuousMove xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">";
    body += "<tptz:ProfileToken>" + token.toUtf8() + "</tptz:ProfileToken>";
    body += "<tptz:Velocity>";
    body += "<tt:PanTilt x=\"" + QByteArray::number(x, 'f', 3) + "\" y=\"" + QByteArray::number(y, 'f', 3) + "\" xmlns:tt=\"http://www.onvif.org/ver10/schema\"/>";
    body += "<tt:Zoom x=\"" + QByteArray::number(z, 'f', 3) + "\" xmlns:tt=\"http://www.onvif.org/ver10/schema\"/>";
    body += "</tptz:Velocity>";
    body += "</tptz:ContinuousMove>";

    QByteArray env = soapWrap("http://www.onvif.org/ver20/ptz/wsdl/ContinuousMove", body);

    QEventLoop loop; QNetworkReply *reply = post(ptzServiceUrl(), "ContinuousMove", env);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();
    reply->deleteLater();
}

void PtzController::stop(bool panTilt, bool zoom, const QString &profileToken) {
    ensureCapabilities();
    const QString token = ensureProfileToken(profileToken);
    if (token.isEmpty() || ptzServiceUrl().isEmpty()) return;

    QByteArray body;
    body += "<tptz:Stop xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">";
    body += "<tptz:ProfileToken>" + token.toUtf8() + "</tptz:ProfileToken>";
    body += QString("<tptz:PanTilt>%1</tptz:PanTilt>").arg(panTilt?"true":"false").toUtf8();
    body += QString("<tptz:Zoom>%1</tptz:Zoom>").arg(zoom?"true":"false").toUtf8();
    body += "</tptz:Stop>";

    QByteArray env = soapWrap("http://www.onvif.org/ver20/ptz/wsdl/Stop", body);

    QEventLoop loop; QNetworkReply *reply = post(ptzServiceUrl(), "Stop", env);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();
    reply->deleteLater();
}

void PtzController::setPreset(const QString &profileToken, const QString &name) {
    ensureCapabilities();
    const QString token = ensureProfileToken(profileToken);
    if (token.isEmpty() || ptzServiceUrl().isEmpty()) return;

    QByteArray body;
    body += "<tptz:SetPreset xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">";
    body += "<tptz:ProfileToken>" + token.toUtf8() + "</tptz:ProfileToken>";
    body += "<tptz:PresetName>" + name.toUtf8() + "</tptz:PresetName>";
    body += "</tptz:SetPreset>";

    QByteArray env = soapWrap("http://www.onvif.org/ver20/ptz/wsdl/SetPreset", body);

    QEventLoop loop; QNetworkReply *reply = post(ptzServiceUrl(), "SetPreset", env);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();
    reply->deleteLater();
}

void PtzController::gotoPresetByName(const QString &profileToken, const QString &name) {
    // In ONVIF you normally use PresetToken; here we find it by name (simple approach)
    // For brevity, we call GetPresets and search by name.
    ensureCapabilities();
    const QString token = ensureProfileToken(profileToken);
    if (token.isEmpty() || ptzServiceUrl().isEmpty()) return;

    // GetPresets
    QByteArray getBody;
    getBody += "<tptz:GetPresets xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">";
    getBody += "<tptz:ProfileToken>" + token.toUtf8() + "</tptz:ProfileToken>";
    getBody += "</tptz:GetPresets>";

    QByteArray env = soapWrap("http://www.onvif.org/ver20/ptz/wsdl/GetPresets", getBody);

    QEventLoop loop; QNetworkReply *reply = post(ptzServiceUrl(), "GetPresets", env);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();

    QString foundToken;
    if (reply->error() == QNetworkReply::NoError) {
        QDomDocument doc; doc.setContent(reply->readAll());
        auto list = doc.elementsByTagName("tptz:Preset");
        for (int i=0;i<list.size();++i) {
            auto e = list.at(i).toElement();
            QString t = e.attribute("token");
            auto names = e.elementsByTagName("tt:Name");
            QString n = names.isEmpty()?QString():names.at(0).toElement().text();
            if (n == name) { foundToken = t; break; }
        }
    }
    reply->deleteLater();

    if (foundToken.isEmpty()) return;

    // GotoPreset
    QByteArray body;
    body += "<tptz:GotoPreset xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">";
    body += "<tptz:ProfileToken>" + token.toUtf8() + "</tptz:ProfileToken>";
    body += "<tptz:PresetToken>" + foundToken.toUtf8() + "</tptz:PresetToken>";
    body += "</tptz:GotoPreset>";

    QByteArray env2 = soapWrap("http://www.onvif.org/ver20/ptz/wsdl/GotoPreset", body);

    QEventLoop loop2; QNetworkReply *reply2 = post(ptzServiceUrl(), "GotoPreset", env2);
    QObject::connect(reply2, &QNetworkReply::finished, &loop2, &QEventLoop::quit);
    QTimer::singleShot(5000, &loop2, &QEventLoop::quit);
    loop2.exec();
    reply2->deleteLater();
}
