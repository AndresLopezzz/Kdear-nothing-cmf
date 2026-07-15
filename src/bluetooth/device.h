#pragma once

#include <QObject>
#include <QBluetoothSocket>
#include <QBluetoothLocalDevice>
#include <QBluetoothAddress>
#include <QTimer>
#include <memory>
#include "protocol.h"
#include "models.h"

namespace kdear {

class Device : public QObject {
    Q_OBJECT

public:
    enum class State {
        Disconnected,
        Scanning,
        Connecting,
        Connected
    };

    explicit Device(QObject* parent = nullptr);
    ~Device();

    State state() const { return m_state; }
    bool isConnected() const { return m_state == State::Connected; }

    // Active model profile (defaults to CMF Buds Pro 2 until a device connects).
    const ModelProfile& profile() const { return *m_profile; }

    Q_INVOKABLE void startScan();
    Q_INVOKABLE void stopScan();
    Q_INVOKABLE void connectToDevice(const QString& address);
    Q_INVOKABLE void disconnect();

    void setANC(int level);
    void setEQ(int preset);
    void setEnhancedBass(bool enabled, uint8_t level);

signals:
    void stateChanged(State state);
    void batteryUpdated(float left, float right, float case_);
    void ancUpdated(int level);
    void eqUpdated(int preset);
    void bassUpdated(bool enabled, uint8_t level);
    void devicesFound(const QStringList& devices);
    void errorOccurred(const QString& error);
    void modelChanged();

private slots:
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketReadyRead();
    void onSocketError(QBluetoothSocket::SocketError error);
    void onBatteryTimeout();

private:
    void sendCommand(const std::vector<uint8_t>& data);
    void processResponse(const std::vector<uint8_t>& data);
    void queryState();

    State m_state = State::Disconnected;
    QBluetoothSocket* m_socket = nullptr;
    QBluetoothLocalDevice* m_localDevice = nullptr;
    QBluetoothAddress m_connectedAddress;
    QString m_deviceName;
    const ModelProfile* m_profile = &defaultProfile();
    QTimer* m_batteryTimer = nullptr;
    std::vector<uint8_t> m_readBuffer;
};

}