#include "MessageValidator.hpp"
#include "MessageSerializer.hpp"

namespace comm {

bool MessageValidator::validate(const Message& msg)
{
    if (msg.header.magic != ExpectedMagic)
        return false;

    if (msg.payload.size() > MaxPayloadSize)
        return false;

    if (msg.header.length != static_cast<uint32_t>(msg.payload.size()))
        return false;

    if (!msg.payload.empty()) {
        const uint32_t expected =
            MessageSerializer::computeCrc32(msg.payload.data(), msg.payload.size());
        if (msg.header.checksum != expected)
            return false;
    }

    return true;
}

} // namespace comm
