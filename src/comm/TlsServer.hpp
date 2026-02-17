#pragma once
#include "api/IServer.hpp"
#include "api/ConnectionConfig.hpp"
#include <memory>

namespace comm::transport { class AsioTlsServer; }

namespace comm {

/**
 * Production IServer implementation.
 * Delegates to AsioTlsServer; handles heartbeat replies for all sessions.
 */
class TlsServer final : public IServer {
public:
    explicit TlsServer(const ConnectionConfig& cfg);
    ~TlsServer() override;

    void start() override;
    void stop()  override;

    void send(SessionId sessionId, const Message& msg) override;
    void broadcast(const Message& msg)                 override;

    void setMessageHandler(std::shared_ptr<IMessageHandler> h)          override;
    void setConnectionObserver(std::shared_ptr<IConnectionObserver> o)  override;

private:
    void onMessage(SessionId sid, const Message& msg);
    void onConnect(SessionId sid);
    void onClose(SessionId sid);
    void sendHeartbeatAck(SessionId sid);

    ConnectionConfig                          config_;
    std::unique_ptr<transport::AsioTlsServer> transport_;

    std::shared_ptr<IMessageHandler>          handler_;
    std::shared_ptr<IConnectionObserver>      observer_;
};

} // namespace comm
