#pragma once
#include "api/Message.hpp"

namespace comm {

class MessageValidator {
public:
    static bool validate(const Message& msg);

private:
    static constexpr uint32_t ExpectedMagic  = 0xDEADBEEF;
    static constexpr uint32_t MaxPayloadSize = 64 * 1024; // 64 KB
};

} // namespace comm
