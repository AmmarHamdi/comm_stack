#pragma once
#include "api/IClient.hpp"
#include "api/ConnectionConfig.hpp"
#include "connection/HeartbeatManager.hpp"
#include "connection/ReconnectPolicy.hpp"
#include <memory>

namespace comm::transport { class AsioTlsClient; }

namespace comm {

/**
 * Production IClient implementation.
 * Composes AsioTlsClient (transport) + HeartbeatManager + ReconnectPolicy.
 * Application code depends only on IClient — no Boost exposure.
 */
class TlsClient final : public IClient {
public:
    explicit TlsClient(const ConnectionConfig& cfg);
    ~TlsClient() override;

    void connect()                                                      override;
    void disconnect()                                                   override;
    void send(const Message& msg)                                       override;
    ConnectionState state() const                                       override;

    void setMessageHandler(std::shared_ptr<IMessageHandler> h)          override;
    void setConnectionObserver(std::shared_ptr<IConnectionObserver> o)  override;

private:
    void onStateChange(ConnectionState s);
    void onInternalMessage(const Message& msg);
    void sendHeartbeat();
    void onKeepaliveTimeout();

    ConnectionConfig                        config_;
    std::unique_ptr<transport::AsioTlsClient> transport_;
    std::unique_ptr<HeartbeatManager>       heartbeat_;
    ReconnectPolicy                         reconnect_;

    std::shared_ptr<IMessageHandler>        handler_;
    std::shared_ptr<IConnectionObserver>    observer_;
};

} // namespace comm
