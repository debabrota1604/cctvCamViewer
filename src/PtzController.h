#pragma once
#include "OnvifClient.h"

class PtzController : public OnvifClient {
    Q_OBJECT
public:
    explicit PtzController(QObject *parent=nullptr);

    // ContinuousMove with pan/tilt/zoom speeds in [-1.0, +1.0]
    void continuousMove(double x, double y, double z, const QString &profileToken = QString());
    void stop(bool panTilt=true, bool zoom=true, const QString &profileToken = QString());

    // Presets
    void setPreset(const QString &profileToken, const QString &name);
    void gotoPresetByName(const QString &profileToken, const QString &name);

private:
    QString ensureProfileToken(const QString &token);
};
