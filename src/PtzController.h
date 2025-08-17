#pragma once
#include <QObject>
#include <QString>

class PtzController : public QObject {
    Q_OBJECT

public:
    explicit PtzController(QObject *parent = nullptr);
    void connectToCamera(const QString &onvifUrl, const QString &username, const QString &password);

    void moveUp();
    void moveDown();
    void moveLeft();
    void moveRight();
    void zoomIn();
    void zoomOut();

signals:
    void logEvent(const QString &msg);

private:
    QString m_onvifUrl;
    QString m_username;
    QString m_password;
};
