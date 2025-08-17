#pragma once
#include <QObject>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class PtzController : public QObject {
    Q_OBJECT
public:
    explicit PtzController(QObject *parent = nullptr);

    void connectToCamera(const QString &onvifUrl,
                         const QString &username,
                         const QString &password,
                         const QString &profileToken);

    // Generic move with normalized speeds in [-1.0, +1.0]
    void move(double pan, double tilt, double zoom);
    void stop();

signals:
    void logEvent(const QString &msg);

private slots:
    void handleReply(QNetworkReply *reply);

private:
    void sendContinuousMove(double pan, double tilt, double zoom);
    void sendStop();

    QString m_onvifUrl;
    QString m_username;
    QString m_password;
    QString m_profileToken;
    QNetworkAccessManager *m_net{nullptr};
};
