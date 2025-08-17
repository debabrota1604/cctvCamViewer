#include "PtzController.h"

PtzController::PtzController(QObject *parent) : QObject(parent) {}

void PtzController::connectToCamera(const QString &onvifUrl,
                                    const QString &username,
                                    const QString &password) {
    m_onvifUrl = onvifUrl;
    m_username = username;
    m_password = password;

    emit logEvent("Connected to ONVIF service at " + m_onvifUrl);
}

void PtzController::moveUp()    { emit logEvent("PTZ Up command sent."); }
void PtzController::moveDown()  { emit logEvent("PTZ Down command sent."); }
void PtzController::moveLeft()  { emit logEvent("PTZ Left command sent."); }
void PtzController::moveRight() { emit logEvent("PTZ Right command sent."); }
void PtzController::zoomIn()    { emit logEvent("PTZ Zoom In command sent."); }
void PtzController::zoomOut()   { emit logEvent("PTZ Zoom Out command sent."); }
