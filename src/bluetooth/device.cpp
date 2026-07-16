#include "device.h"
#include <QBluetoothAddress>
#include <QBluetoothUuid>
#include <QProcess>
#include <QRegularExpression>
#include <QTimer>
#include <QDebug>

namespace kdear {

static const QBluetoothUuid SPP_UUID(QStringLiteral("aeac4a03-dff5-498f-843a-34487cf133eb"));

Device::Device(QObject* parent)
    : QObject(parent)
{
    m_socket = new QBluetoothSocket(QBluetoothServiceInfo::RfcommProtocol, this);
    m_batteryTimer = new QTimer(this);
    m_localDevice = new QBluetoothLocalDevice(this);

    m_batteryTimer->setInterval(30000);

    connect(m_socket, &QBluetoothSocket::connected,
            this, &Device::onSocketConnected);
    connect(m_socket, &QBluetoothSocket::disconnected,
            this, &Device::onSocketDisconnected);
    connect(m_socket, &QBluetoothSocket::readyRead,
            this, &Device::onSocketReadyRead);
    connect(m_socket, &QBluetoothSocket::errorOccurred,
            this, &Device::onSocketError);

    connect(m_batteryTimer, &QTimer::timeout,
            this, &Device::onBatteryTimeout);

    // System-level BT disconnect (device goes in case, out of range, etc.)
    connect(m_localDevice, &QBluetoothLocalDevice::deviceDisconnected,
            this, [this](const QBluetoothAddress& addr) {
        if (m_state == State::Connected && addr == m_connectedAddress) {
            qDebug() << "BT system disconnect:" << addr.toString();
            m_batteryTimer->stop();
            m_socket->abort();
            m_state = State::Disconnected;
            emit stateChanged(m_state);
        }
    });
}

Device::~Device() {
    disconnect();
}

void Device::startScan() {
    m_state = State::Scanning;
    emit stateChanged(m_state);

    QStringList devices;

    QProcess proc;
    proc.setEnvironment(QProcess::systemEnvironment() << "TERM=dumb");
    proc.start("bluetoothctl", {"devices"});
    proc.waitForFinished(5000);
    QString output = proc.readAllStandardOutput();

    QRegularExpression re("^Device\\s+([0-9A-Fa-f:]{17})\\s+(.+)$", QRegularExpression::MultilineOption);
    QRegularExpressionMatchIterator it = re.globalMatch(output);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        QString addr = match.captured(1);
        QString name = match.captured(2).trimmed();
        // Format: "NAME\tADDR" — QML shows name, connectDevice receives full string
        devices << name + "\t" + addr;
    }

    m_state = State::Disconnected;
    emit stateChanged(m_state);
    emit devicesFound(devices);
}

void Device::stopScan() {
}

void Device::connectToDevice(const QString& address) {
    // Abort any existing connection attempt before starting a new one
    if (m_socket->state() != QBluetoothSocket::SocketState::UnconnectedState) {
        m_socket->abort();
    }

    m_state = State::Connecting;
    emit stateChanged(m_state);

    // Entry format: "NAME\tADDR" or legacy "ADDR (...)"
    QString cleanAddr = address.contains('\t') ? address.split('\t').last().trimmed()
                                               : address.split(' ').first();
    m_deviceName = address.contains('\t') ? address.split('\t').first().trimmed() : QString();
    QBluetoothAddress addr(cleanAddr);
    m_connectedAddress = addr;
    m_socket->connectToService(addr, SPP_UUID);
}

void Device::disconnect() {
    m_batteryTimer->stop();
    m_socket->disconnectFromService();
    m_state = State::Disconnected;
    emit stateChanged(m_state);
}

// After a SET, the earbuds apply the change but don't push us the new value.
// Re-read it shortly after so State reflects reality (otherwise the UI reverts
// to the stale connect-time value once the optimistic hint expires).
void Device::setANC(int level) {
    sendCommand(Protocol::setANC(static_cast<ANCLevel>(level)));
    QTimer::singleShot(300, this, [this] { sendCommand(Protocol::getANC()); });
}

void Device::setEQ(int preset) {
    sendCommand(Protocol::setEQ(static_cast<EQPreset>(preset)));
    QTimer::singleShot(300, this, [this] { sendCommand(Protocol::getListeningMode()); });
}

void Device::setEnhancedBass(bool enabled, uint8_t level) {
    sendCommand(Protocol::setEnhancedBass(enabled, level));
    QTimer::singleShot(300, this, [this] { sendCommand(Protocol::getEnhancedBass()); });
}

void Device::onSocketConnected() {
    m_state = State::Connected;
    // Resolve the model profile from the device name (feature gating + assets).
    m_profile = &profileForName(m_deviceName);
    emit modelChanged();
    emit stateChanged(m_state);
    queryState();
    m_batteryTimer->start();
}

void Device::onSocketDisconnected() {
    m_batteryTimer->stop();
    m_state = State::Disconnected;
    emit stateChanged(m_state);
}

void Device::onSocketReadyRead() {
    QByteArray data = m_socket->readAll();
    m_readBuffer.insert(m_readBuffer.end(), data.begin(), data.end());

    while (m_readBuffer.size() >= 10) {
        if (m_readBuffer[0] != PROTOCOL_MAGIC) {
            m_readBuffer.erase(m_readBuffer.begin());
            continue;
        }

        uint8_t payloadLen = m_readBuffer[5];
        uint16_t packetLen = 8 + payloadLen + 2;

        if (m_readBuffer.size() < packetLen) break;

        std::vector<uint8_t> response(m_readBuffer.begin(), m_readBuffer.begin() + packetLen);
        m_readBuffer.erase(m_readBuffer.begin(), m_readBuffer.begin() + packetLen);

        processResponse(response);
    }
}

void Device::onSocketError(QBluetoothSocket::SocketError error) {
    QString errorMsg = QString("Socket error: %1").arg(static_cast<int>(error));
    m_state = State::Disconnected;
    emit stateChanged(m_state);
    emit errorOccurred(errorMsg);
}

void Device::onBatteryTimeout() {
    if (m_state != State::Connected) return;
    sendCommand(Protocol::getBattery());
}

void Device::sendCommand(const std::vector<uint8_t>& data) {
    if (m_state != State::Connected) return;
    m_socket->write(reinterpret_cast<const char*>(data.data()), data.size());
}

void Device::processResponse(const std::vector<uint8_t>& response) {
    if (response.size() < 10) return;

    // Debug: log raw response bytes
    QString hex;
    for (size_t i = 0; i < response.size(); ++i)
        hex += QString::asprintf("%02X ", response[i]);
    qDebug() << "RX:" << hex.trimmed();

    uint16_t cmd = response[3] | (response[4] << 8);

    if (cmd == CMD_RESP_BATTERY || cmd == CMD_NOTIF_BATTERY) {
        float left = -1, right = -1, case_ = -1;
        uint8_t connectedDevices = response[8];

        for (uint8_t i = 0; i < connectedDevices; ++i) {
            uint8_t deviceId = response[9 + i * 2];
            uint8_t batteryByte = response[10 + i * 2];
            uint8_t level = batteryByte & 0x7F;

            switch (deviceId) {
                case 0x02: left = level; break;
                case 0x03: right = level; break;
                case 0x04: case_ = level; break;
            }
        }

        emit batteryUpdated(left, right, case_);
    } else if (cmd == CMD_RESP_ANC || cmd == CMD_NOTIF_ANC) {
        int level = Protocol::parseANCLevel(response);
        emit ancUpdated(level);
    } else if (cmd == CMD_RESP_LISTENING_MODE) {
        int preset = Protocol::parseEQPreset(response);
        emit eqUpdated(preset);
    } else if (cmd == CMD_RESP_ENHANCED_BASS) {
        bool enabled = response[8] == 0x01;
        uint8_t level = response[9] / 2;
        emit bassUpdated(enabled, level);
    }
}

void Device::queryState() {
    sendCommand(Protocol::getBattery());
    sendCommand(Protocol::getANC());
    sendCommand(Protocol::getListeningMode());
    sendCommand(Protocol::getEnhancedBass());
}

}