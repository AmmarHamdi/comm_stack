#include "TlsServer.hpp"
#include "transport/AsioTlsServer.hpp"

namespace comm {

TlsServer::TlsServer(const ConnectionConfig& cfg)
    : config_(cfg)
    , transport_(std::make_unique<transport::AsioTlsServer>(cfg))
{
    transport_->setMessageCallback([this](SessionId sid, const Message& m) {
        onMessage(sid, m);
    });
    transport_->setConnectCallback([this](SessionId sid) {
        onConnect(sid);
    });
    transport_->setCloseCallback([this](SessionId sid) {
        onClose(sid);
    });
    transport_->setErrorCallback([this](const std::string& e) {
        if (observer_) observer_->onError(e);
    });
}

TlsServer::~TlsServer()
{
    stop();
}

void TlsServer::start()  { transport_->start(); }
void TlsServer::stop()   { transport_->stop(); }

void TlsServer::send(SessionId sessionId, const Message& msg)
{
    transport_->send(sessionId, msg);
}

void TlsServer::broadcast(const Message& msg)
{
    transport_->broadcast(msg);
}

void TlsServer::setMessageHandler(std::shared_ptr<IMessageHandler> h)
{
    handler_ = std::move(h);
}

void TlsServer::setConnectionObserver(std::shared_ptr<IConnectionObserver> o)
{
    observer_ = std::move(o);
}

// ── Private ────────────────────────────────────────────────────────────────

void TlsServer::onMessage(SessionId sid, const Message& msg)
{
    // Auto-reply to heartbeats
    if (static_cast<MessageType>(msg.header.type) == MessageType::Heartbeat) {
        sendHeartbeatAck(sid);
        return;
    }
    if (handler_) handler_->onMessage(msg);
}

void TlsServer::onConnect(SessionId sid)
{
    if (observer_) observer_->onStateChanged(ConnectionState::Connected);
}

void TlsServer::onClose(SessionId sid)
{
    if (observer_) observer_->onStateChanged(ConnectionState::Disconnected);
}

void TlsServer::sendHeartbeatAck(SessionId sid)
{
    Message ack;
    ack.header.magic    = 0xDEADBEEF;
    ack.header.type     = static_cast<uint16_t>(MessageType::HeartbeatAck);
    ack.header.length   = 0;
    ack.header.checksum = 0;
    transport_->send(sid, ack);
}

} // namespace comm
