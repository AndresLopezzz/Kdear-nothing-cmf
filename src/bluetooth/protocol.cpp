#include "protocol.h"
#include <algorithm>

namespace kdear {

uint16_t Protocol::crc16(const std::vector<uint8_t>& data) {
    uint16_t crc = 0xFFFF;
    for (uint8_t byte : data) {
        crc ^= byte;
        for (int j = 0; j < 8; ++j) {
            crc = (crc & 1) ? ((crc >> 1) ^ 0xA001) : (crc >> 1);
        }
    }
    return crc;
}

std::vector<uint8_t> Protocol::buildCommand(uint16_t command, const std::vector<uint8_t>& payload) {
    static uint8_t operationId = 0;

    std::vector<uint8_t> header(PROTOCOL_HEADER_SIZE);
    header[0] = PROTOCOL_MAGIC;
    header[1] = 0x60;
    header[2] = PROTOCOL_VERSION;
    header[3] = command & 0xFF;
    header[4] = (command >> 8) & 0xFF;
    header[5] = static_cast<uint8_t>(payload.size());
    header[6] = 0x00;
    header[7] = ++operationId;

    std::vector<uint8_t> packet;
    packet.reserve(header.size() + payload.size() + PROTOCOL_CRC_SIZE);
    packet.insert(packet.end(), header.begin(), header.end());
    packet.insert(packet.end(), payload.begin(), payload.end());

    std::vector<uint8_t> crcData(header.begin(), header.end());
    crcData.insert(crcData.end(), payload.begin(), payload.end());

    uint16_t crc = crc16(crcData);
    packet.push_back(crc & 0xFF);
    packet.push_back((crc >> 8) & 0xFF);

    return packet;
}

std::vector<uint8_t> Protocol::parseResponse(const std::vector<uint8_t>& data) {
    if (data.size() < 10 || data[0] != PROTOCOL_MAGIC) {
        return {};
    }
    return data;
}

std::vector<uint8_t> Protocol::setANC(ANCLevel level) {
    std::vector<uint8_t> payload = {0x01, static_cast<uint8_t>(level), 0x00};
    return buildCommand(CMD_SET_ANC, payload);
}

std::vector<uint8_t> Protocol::setEQ(EQPreset preset) {
    std::vector<uint8_t> payload = {static_cast<uint8_t>(preset), 0x00};
    return buildCommand(CMD_SET_LISTENING_MODE, payload);
}

std::vector<uint8_t> Protocol::setEnhancedBass(bool enabled, uint8_t level) {
    uint8_t enabledByte = enabled ? 0x01 : 0x00;
    std::vector<uint8_t> payload = {enabledByte, static_cast<uint8_t>(level * 2)};
    return buildCommand(CMD_SET_ENHANCED_BASS, payload);
}

std::vector<uint8_t> Protocol::getBattery() {
    return buildCommand(CMD_READ_BATTERY, {});
}

std::vector<uint8_t> Protocol::getANC() {
    return buildCommand(CMD_READ_ANC, {});
}

std::vector<uint8_t> Protocol::getListeningMode() {
    return buildCommand(CMD_READ_LISTENING_MODE, {});
}

std::vector<uint8_t> Protocol::getEnhancedBass() {
    return buildCommand(CMD_READ_ENHANCED_BASS, {});
}

int Protocol::parseANCLevel(const std::vector<uint8_t>& response) {
    if (response.size() < 10) return 0;
    return response[9];
}

int Protocol::parseEQPreset(const std::vector<uint8_t>& response) {
    if (response.size() < 10) return 0;
    return response[8];
}

int Protocol::parseBassLevel(const std::vector<uint8_t>& response) {
    if (response.size() < 10) return 0;
    return response[9];
}

}