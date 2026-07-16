#pragma once

#include <QObject>
#include <QStringList>
#include "bluetooth/device.h"

namespace kdear {

class State : public QObject {
    Q_OBJECT
    Q_PROPERTY(float leftBattery READ leftBattery NOTIFY leftBatteryChanged)
    Q_PROPERTY(float rightBattery READ rightBattery NOTIFY rightBatteryChanged)
    Q_PROPERTY(float caseBattery READ caseBattery NOTIFY caseBatteryChanged)
    Q_PROPERTY(int ancMode READ ancMode NOTIFY ancModeChanged)
    Q_PROPERTY(int eqPreset READ eqPreset NOTIFY eqPresetChanged)
    Q_PROPERTY(int bassLevel READ bassLevel NOTIFY bassLevelChanged)
    Q_PROPERTY(bool bassEnabled READ bassEnabled NOTIFY bassEnabledChanged)
    Q_PROPERTY(int connectionState READ connectionState NOTIFY connectionStateChanged)
    Q_PROPERTY(QStringList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    // Active model profile (feature gating + assets for the UI).
    Q_PROPERTY(QString modelName READ modelName NOTIFY modelChanged)
    Q_PROPERTY(QString assetPrefix READ assetPrefix NOTIFY modelChanged)
    Q_PROPERTY(bool hasANC READ hasANC NOTIFY modelChanged)
    Q_PROPERTY(bool hasAncStrength READ hasAncStrength NOTIFY modelChanged)
    Q_PROPERTY(bool hasEQ READ hasEQ NOTIFY modelChanged)
    Q_PROPERTY(bool hasBass READ hasBass NOTIFY modelChanged)

public:
    static State* instance();

    // Properties
    float leftBattery() const;
    float rightBattery() const;
    float caseBattery() const;
    int ancMode() const;
    int eqPreset() const;
    int bassLevel() const;
    bool bassEnabled() const;
    int connectionState() const;
    QStringList devices() const;
    QString lastError() const;
    QString modelName() const;
    QString assetPrefix() const;
    bool hasANC() const;
    bool hasAncStrength() const;
    bool hasEQ() const;
    bool hasBass() const;

    // QML-invokable methods
    Q_INVOKABLE void startScan();
    Q_INVOKABLE void stopScan();
    Q_INVOKABLE void connectDevice(const QString& address);
    Q_INVOKABLE void disconnectDevice();
    Q_INVOKABLE void setANC(int mode);
    Q_INVOKABLE void setEQ(int preset);
    Q_INVOKABLE void setBass(bool enabled, int level);

    // Full state as a single JSON string. The plasmoid polls this over D-Bus
    // (one call instead of ten property reads) and JSON.parse()s it.
    QString snapshotJson() const;

signals:
    void leftBatteryChanged();
    void rightBatteryChanged();
    void caseBatteryChanged();
    void ancModeChanged();
    void eqPresetChanged();
    void bassLevelChanged();
    void bassEnabledChanged();
    void connectionStateChanged();
    void devicesChanged();
    void lastErrorChanged();
    void modelChanged();
    void errorOccurred(const QString& error);

private:
    State();
    Device* m_device;
    QStringList m_devices;
    QString m_lastError;
    float m_leftBattery = -1;
    float m_rightBattery = -1;
    float m_caseBattery = -1;
    int m_ancMode = 0;
    int m_eqPreset = 0;
    int m_bassLevel = 1;
    bool m_bassEnabled = false;
};

}