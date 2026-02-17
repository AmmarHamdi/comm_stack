#pragma once
#include <cstdint>
#include <vector>

namespace comm {

enum class MessageType : uint16_t {
    Heartbeat    = 0x0001,
    HeartbeatAck = 0x0002,
    Data         = 0x0010,
    Error        = 0x00FF,
};

#pragma pack(push, 1)
struct MessageHeader {
    uint32_t magic    = 0xDEADBEEF;
    uint16_t type     = 0;
    uint32_t length   = 0;   // payload length in bytes
    uint32_t checksum = 0;   // CRC32 of payload
    uint32_t sequence = 0;
};
#pragma pack(pop)

struct Message {
    MessageHeader        header;
    std::vector<uint8_t> payload;
};

} // namespace comm
