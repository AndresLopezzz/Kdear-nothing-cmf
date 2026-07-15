#pragma once

#include <cstdint>
#include <vector>

namespace kdear {

constexpr uint8_t PROTOCOL_MAGIC = 0x55;
constexpr uint8_t PROTOCOL_VERSION = 0x01;
constexpr uint16_t PROTOCOL_HEADER_SIZE = 8;
constexpr uint16_t PROTOCOL_CRC_SIZE = 2;

// Request command IDs (sent to device)
constexpr uint16_t CMD_READ_BATTERY         = 0xC007;
constexpr uint16_t CMD_READ_ANC             = 0xC01E;
constexpr uint16_t CMD_SET_ANC              = 0xF00F;
constexpr uint16_t CMD_SET_EQ               = 0xF010;
constexpr uint16_t CMD_READ_LISTENING_MODE  = 0xC01F;
constexpr uint16_t CMD_SET_LISTENING_MODE   = 0xF01D;
constexpr uint16_t CMD_READ_ENHANCED_BASS   = 0xC04E;
constexpr uint16_t CMD_SET_ENHANCED_BASS    = 0xF051;

// Response command IDs (received from device)
constexpr uint16_t CMD_RESP_BATTERY         = 0x4007;
constexpr uint16_t CMD_NOTIF_BATTERY        = 0xE001;
constexpr uint16_t CMD_RESP_ANC             = 0x401E;
constexpr uint16_t CMD_NOTIF_ANC            = 0xE003;
constexpr uint16_t CMD_RESP_LISTENING_MODE  = 0x401F;
constexpr uint16_t CMD_RESP_ENHANCED_BASS   = 0x404E;

enum class ANCLevel : uint8_t {
    Off = 0x05,
    Transparency = 0x07,
    NC_Low = 0x03,
    NC_Strong = 0x01,
    NC_Mid = 0x02,
    NC_Adaptive = 0x04
};

enum class EQPreset : uint8_t {
    Original = 0x00,
    BassBoost = 0x01,
    TrebleBoost = 0x02,
    Balanced = 0x03,
    Vocal = 0x04,
    Classical = 0x05,
    Custom = 0x06
};

struct Protocol {
    static uint16_t crc16(const std::vector<uint8_t>& data);
    static std::vector<uint8_t> buildCommand(uint16_t command, const std::vector<uint8_t>& payload);
    static std::vector<uint8_t> parseResponse(const std::vector<uint8_t>& data);

    static std::vector<uint8_t> setANC(ANCLevel level);
    static std::vector<uint8_t> setEQ(EQPreset preset);
    static std::vector<uint8_t> setEnhancedBass(bool enabled, uint8_t level);
    static std::vector<uint8_t> getBattery();
    static std::vector<uint8_t> getANC();
    static std::vector<uint8_t> getListeningMode();
    static std::vector<uint8_t> getEnhancedBass();

    static int parseANCLevel(const std::vector<uint8_t>& response);
    static int parseEQPreset(const std::vector<uint8_t>& response);
    static int parseBassLevel(const std::vector<uint8_t>& response);
};

}