#include "MessageSerializer.hpp"
#include <cstring>
#include <stdexcept>

#ifdef _WIN32
#  include <winsock2.h>
#else
#  include <arpa/inet.h>
#endif

namespace comm {

// Simple CRC32 (no-table version; replace with a table-based impl for production throughput)
uint32_t MessageSerializer::computeCrc32(const uint8_t* data, size_t len)
{
    uint32_t crc = 0xFFFFFFFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320;
            else
                crc >>= 1;
        }
    }
    return ~crc;
}

std::vector<uint8_t> MessageSerializer::serialize(const Message& msg)
{
    const size_t totalSize = sizeof(MessageHeader) + msg.payload.size();
    std::vector<uint8_t> buf(totalSize);

    // Build header with network byte order
    MessageHeader wire = {};
    wire.magic    = htonl(msg.header.magic);
    wire.type     = htons(msg.header.type);
    wire.length   = htonl(static_cast<uint32_t>(msg.payload.size()));
    wire.sequence = htonl(msg.header.sequence);
    wire.checksum = htonl(computeCrc32(msg.payload.data(), msg.payload.size()));

    std::memcpy(buf.data(), &wire, sizeof(MessageHeader));
    if (!msg.payload.empty()) {
        std::memcpy(buf.data() + sizeof(MessageHeader),
                    msg.payload.data(), msg.payload.size());
    }
    return buf;
}

Message MessageSerializer::deserialize(const MessageHeader& rawHeader,
                                       std::vector<uint8_t> payload)
{
    Message msg;
    msg.header.magic    = ntohl(rawHeader.magic);
    msg.header.type     = ntohs(rawHeader.type);
    msg.header.length   = ntohl(rawHeader.length);
    msg.header.checksum = ntohl(rawHeader.checksum);
    msg.header.sequence = ntohl(rawHeader.sequence);
    msg.payload         = std::move(payload);
    return msg;
}

} // namespace comm
