#include "OnvifClient.h"
#include<QRandomGenerator>
#include <QCryptographicHash>
#include <QDomDocument>
#include <QEventLoop>
#include <QTimer>

static QString joinUrl(const QString &base, const QString &path) {
    if (path.startsWith("http")) return path;
    QUrl b(base); QUrl p(path);
    return b.resolved(p).toString();
}

OnvifClient::OnvifClient(QObject *parent) : QObject(parent) {}

void OnvifClient::setDeviceAddress(const QString &deviceServiceUrl) { m_deviceUrl = deviceServiceUrl; m_mediaService.clear(); m_ptzService.clear(); }
void OnvifClient::setCredentials(const QString &user, const QString &pass) { m_user = user; m_pass = pass; }

QByteArray OnvifClient::buildWsSecurityHeader(const QDateTime &createdUtc) const {
    // WS-UsernameToken with PasswordDigest = Base64( SHA1( nonce + created + password ) )
    QByteArray nonce = QByteArray::number(QRandomGenerator::global()->generate64());
    QString created = createdUtc.toString(Qt::ISODateWithMs) + "Z"; // ensure Z suffix

    QByteArray digestInput = nonce + created.toUtf8() + m_pass.toUtf8();
    QByteArray sha1 = QCryptographicHash::hash(digestInput, QCryptographicHash::Sha1);
    QByteArray digest = sha1.toBase64();
    QByteArray nonce64 = nonce.toBase64();

    QByteArray header;
    header += "<wsse:Security soap:mustUnderstand=\"1\" xmlns:wsse=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd\" xmlns:wsu=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd\">";
    header += "<wsse:UsernameToken>";
    header += "<wsse:Username>" + m_user.toUtf8() + "</wsse:Username>";
    header += "<wsse:Password Type=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-username-token-profile-1.0#PasswordDigest\">" + digest + "</wsse:Password>";
    header += "<wsse:Nonce EncodingType=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-soap-message-security-1.0#Base64Binary\">" + nonce64 + "</wsse:Nonce>";
    header += "<wsu:Created>" + created.toUtf8() + "</wsu:Created>";
    header += "</wsse:UsernameToken>";
    header += "</wsse:Security>";
    return header;
}

QByteArray OnvifClient::soapWrap(const QString &action, const QByteArray &body) const {
    QDateTime createdUtc = QDateTime::currentDateTimeUtc();
    QByteArray header = buildWsSecurityHeader(createdUtc);

    QByteArray env;
    env += "<soap:Envelope xmlns:soap=\"http://www.w3.org/2003/05/soap-envelope\" xmlns:trt=\"http://www.onvif.org/ver10/media/wsdl\" xmlns:tds=\"http://www.onvif.org/ver10/device/wsdl\" xmlns:tptz=\"http://www.onvif.org/ver20/ptz/wsdl\">";
    env += "<soap:Header>" + header + "</soap:Header>";
    env += "<soap:Body>" + body + "</soap:Body>";
    env += "</soap:Envelope>";
    return env;
}

QNetworkReply* OnvifClient::post(const QString &url, const QString &action, const QByteArray &envelope) {
    QNetworkRequest req{QUrl(url)};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/soap+xml; charset=utf-8; action=\"" + action.toUtf8() + "\"");
    auto *reply = m_nam.post(req, envelope);
    return reply;
}

void OnvifClient::ensureCapabilities() {
    if (!m_mediaService.isEmpty() && !m_ptzService.isEmpty()) return;

    QByteArray body = "<tds:GetCapabilities><tds:Category>All</tds:Category></tds:GetCapabilities>";
    QByteArray env = soapWrap("http://www.onvif.org/ver10/device/wsdl/GetCapabilities", body);

    QEventLoop loop; QNetworkReply *reply = post(m_deviceUrl, "GetCapabilities", env);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) { reply->deleteLater(); return; }

    QDomDocument doc; doc.setContent(reply->readAll()); reply->deleteLater();

    auto elems = doc.elementsByTagName("tt:Media");
    if (!elems.isEmpty()) {
        auto e = elems.at(0).toElement();
        auto addr = e.elementsByTagName("tt:XAddr").at(0).toElement().text();
        m_mediaService = addr;
    }
    elems = doc.elementsByTagName("tt:PTZ");
    if (!elems.isEmpty()) {
        auto e = elems.at(0).toElement();
        auto addr = e.elementsByTagName("tt:XAddr").at(0).toElement().text();
        m_ptzService = addr;
    }
}

QList<OnvifProfileInfo> OnvifClient::getProfiles() {
    ensureCapabilities();
    QList<OnvifProfileInfo> out;

    if (m_mediaService.isEmpty()) return out;

    QByteArray body = "<trt:GetProfiles/>";
    QByteArray env = soapWrap("http://www.onvif.org/ver10/media/wsdl/GetProfiles", body);

    QEventLoop loop; QNetworkReply *reply = post(m_mediaService, "GetProfiles", env);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) { reply->deleteLater(); return out; }

    QDomDocument doc; doc.setContent(reply->readAll()); reply->deleteLater();
    auto list = doc.elementsByTagName("trt:Profiles");
    for (int i=0;i<list.size();++i) {
        auto e = list.at(i).toElement();
        OnvifProfileInfo p;
        p.token = e.attribute("token");
        // Try to get a nice name
        auto nameNodes = e.elementsByTagName("tt:Name");
        p.friendlyName = nameNodes.isEmpty() ? p.token : nameNodes.at(0).toElement().text();
        out.push_back(p);
    }
    return out;
}
