#pragma once
#include "Message.hpp"

namespace comm {

class IMessageHandler {
public:
    virtual ~IMessageHandler() = default;
    virtual void onMessage(const Message& msg) = 0;
};

} // namespace comm
