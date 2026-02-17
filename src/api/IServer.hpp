#pragma once
#include "ConnectionConfig.hpp"
#include "ConnectionState.hpp"
#include "IMessageHandler.hpp"
#include "IConnectionObserver.hpp"
#include "Message.hpp"
#include <cstdint>
#include <memory>

namespace comm {

using SessionId = uint64_t;

class IServer {
public:
    virtual ~IServer() = default;

    virtual void start() = 0;
    virtual void stop()  = 0;

    virtual void send(SessionId sessionId, const Message& msg) = 0;
    virtual void broadcast(const Message& msg)                 = 0;

    virtual void setMessageHandler(std::shared_ptr<IMessageHandler>)      = 0;
    virtual void setConnectionObserver(std::shared_ptr<IConnectionObserver>) = 0;
};

} // namespace comm
