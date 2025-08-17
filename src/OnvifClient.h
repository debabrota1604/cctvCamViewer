#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QDateTime>

struct OnvifProfileInfo {
    QString token;
    QString friendlyName;
};

class OnvifClient : public QObject {
    Q_OBJECT
public:
    explicit OnvifClient(QObject *parent=nullptr);

    void setDeviceAddress(const QString &deviceServiceUrl); // e.g. http://IP:port/onvif/device_service or base http://IP:port
    void setCredentials(const QString &user, const QString &pass);

    // Media & PTZ endpoints are discovered via GetCapabilities
    QString mediaServiceUrl() const { return m_mediaService; }
    QString ptzServiceUrl()   const { return m_ptzService; }

    QList<OnvifProfileInfo> getProfiles();

protected:
    QByteArray buildWsSecurityHeader(const QDateTime &createdUtc) const;
    QByteArray soapWrap(const QString &action, const QByteArray &body) const;
    QNetworkReply* post(const QString &url, const QString &action, const QByteArray &envelope);

    void ensureCapabilities();

protected:
    QNetworkAccessManager m_nam;
    QString m_deviceUrl; // device service or base
    QString m_mediaService;
    QString m_ptzService;
    QString m_user, m_pass;
};
