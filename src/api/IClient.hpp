#pragma once
#include "ConnectionConfig.hpp"
#include "ConnectionState.hpp"
#include "IMessageHandler.hpp"
#include "IConnectionObserver.hpp"
#include "Message.hpp"
#include <memory>

namespace comm {

class IClient {
public:
    virtual ~IClient() = default;

    virtual void connect()             = 0;
    virtual void disconnect()          = 0;
    virtual void send(const Message&)  = 0;
    virtual ConnectionState state() const = 0;

    virtual void setMessageHandler(std::shared_ptr<IMessageHandler>)      = 0;
    virtual void setConnectionObserver(std::shared_ptr<IConnectionObserver>) = 0;
};

} // namespace comm
