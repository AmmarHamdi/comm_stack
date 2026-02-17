#pragma once
#include "api/Message.hpp"
#include <vector>
#include <cstdint>

namespace comm {

/**
 * Handles host<->network byte order conversion and CRC32 checksum.
 * All wire transfers must go through serialize/deserialize.
 */
class MessageSerializer {
public:
    /// Encode message to network byte order bytes (ready to send)
    static std::vector<uint8_t> serialize(const Message& msg);

    /// Decode from network byte order header + raw payload
    static Message deserialize(const MessageHeader& rawHeader,
                               std::vector<uint8_t> payload);

    static uint32_t computeCrc32(const uint8_t* data, size_t len);
};

} // namespace comm
