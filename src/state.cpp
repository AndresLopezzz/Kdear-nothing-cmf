#include "state.h"

#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTimer>

namespace kdear {

// Persisted last-connected device address, for auto-reconnect on daemon start.
static QString lastDeviceFile() {
    return QDir::homePath() + QStringLiteral("/.config/kdear/last-device");
}

static QString loadLastDevice() {
    QFile f(lastDeviceFile());
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(f.readAll()).trimmed();
}

static void saveLastDevice(const QString& address) {
    QDir().mkpath(QFileInfo(lastDeviceFile()).absolutePath());
    QFile f(lastDeviceFile());
    if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        f.write(address.toUtf8());
}

State* State::instance() {
    static State inst;
    return &inst;
}

State::State() {
    m_device = new Device(this);

    connect(m_device, &Device::batteryUpdated, this, [this](float l, float r, float c) {
        m_leftBattery = l;
        m_rightBattery = r;
        m_caseBattery = c;
        emit leftBatteryChanged();
        emit rightBatteryChanged();
        emit caseBatteryChanged();
    });

    connect(m_device, &Device::ancUpdated, this, [this](int level) {
        m_ancMode = level;
        emit ancModeChanged();
    });

    connect(m_device, &Device::eqUpdated, this, [this](int preset) {
        m_eqPreset = preset;
        emit eqPresetChanged();
    });

    connect(m_device, &Device::bassUpdated, this, [this](bool enabled, uint8_t level) {
        m_bassEnabled = enabled;
        m_bassLevel = level;
        emit bassEnabledChanged();
        emit bassLevelChanged();
    });

    connect(m_device, &Device::devicesFound, this, [this](const QStringList& devices) {
        m_devices = devices;
        emit devicesChanged();
    });

    connect(m_device, &Device::errorOccurred, this, [this](const QString& error) {
        m_lastError = error;
        emit lastErrorChanged();
        emit errorOccurred(error);
    });

    connect(m_device, &Device::stateChanged, this, &State::connectionStateChanged);
    connect(m_device, &Device::modelChanged, this, &State::modelChanged);

    // Auto-reconnect to the last device shortly after startup (give the BT
    // stack a moment to come up). Fired via the event loop, not in ctor.
    const QString last = loadLastDevice();
    if (!last.isEmpty()) {
        QTimer::singleShot(1500, this, [this, last]() {
            if (m_device->state() == Device::State::Disconnected)
                m_device->connectToDevice(last);
        });
    }
}

float State::leftBattery() const { return m_leftBattery; }
float State::rightBattery() const { return m_rightBattery; }
float State::caseBattery() const { return m_caseBattery; }
int State::ancMode() const { return m_ancMode; }
int State::eqPreset() const { return m_eqPreset; }
int State::bassLevel() const { return m_bassLevel; }
bool State::bassEnabled() const { return m_bassEnabled; }
int State::connectionState() const { return static_cast<int>(m_device->state()); }
QStringList State::devices() const { return m_devices; }
QString State::lastError() const { return m_lastError; }

void State::startScan() {
    m_devices.clear();
    emit devicesChanged();
    m_device->startScan();
}

void State::stopScan() {
    m_device->stopScan();
}

void State::connectDevice(const QString& address) {
    saveLastDevice(address);
    m_device->connectToDevice(address);
}

void State::disconnectDevice() {
    m_device->disconnect();
}

// Setters only send the command. State updates come from the device response
// (Device::ancUpdated/eqUpdated/bassUpdated), so there's no race with the
// response parser — a "click registers but state doesn't change on first
// click" symptom means the parser is wrong, not the state update.
void State::setANC(int mode) {
    m_device->setANC(mode);
}

void State::setEQ(int preset) {
    m_device->setEQ(preset);
}

void State::setBass(bool enabled, int level) {
    m_device->setEnhancedBass(enabled, level);
}

QString State::modelName() const     { return m_device->profile().displayName; }
QString State::assetPrefix() const   { return m_device->profile().assetPrefix; }
bool State::hasANC() const           { return m_device->profile().hasANC; }
bool State::hasAncStrength() const   { return m_device->profile().hasAncStrength; }
bool State::hasEQ() const            { return m_device->profile().hasEQ; }
bool State::hasBass() const          { return m_device->profile().hasBass; }

QString State::snapshotJson() const {
    QJsonObject o;
    o[QStringLiteral("leftBattery")]     = m_leftBattery;
    o[QStringLiteral("rightBattery")]    = m_rightBattery;
    o[QStringLiteral("caseBattery")]     = m_caseBattery;
    o[QStringLiteral("ancMode")]         = m_ancMode;
    o[QStringLiteral("eqPreset")]        = m_eqPreset;
    o[QStringLiteral("bassLevel")]       = m_bassLevel;
    o[QStringLiteral("bassEnabled")]     = m_bassEnabled;
    o[QStringLiteral("connectionState")] = connectionState();
    o[QStringLiteral("lastError")]       = m_lastError;
    o[QStringLiteral("devices")]         = QJsonArray::fromStringList(m_devices);
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}

}