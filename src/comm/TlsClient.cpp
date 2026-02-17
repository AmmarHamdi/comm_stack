#include "TlsClient.hpp"
#include "transport/AsioTlsClient.hpp"

namespace comm {

TlsClient::TlsClient(const ConnectionConfig& cfg)
    : config_(cfg)
    , transport_(std::make_unique<transport::AsioTlsClient>(cfg))
    , reconnect_(cfg)
{
    transport_->setMessageCallback([this](const Message& m) {
        onInternalMessage(m);
    });
    transport_->setStateCallback([this](ConnectionState s) {
        onStateChange(s);
    });
    transport_->setErrorCallback([this](const std::string& e) {
        if (observer_) observer_->onError(e);
    });
}

TlsClient::~TlsClient()
{
    disconnect();
}

void TlsClient::connect()
{
    reconnect_.reset();
    transport_->connect();
}

void TlsClient::disconnect()
{
    if (heartbeat_) heartbeat_->stop();
    transport_->disconnect();
}

void TlsClient::send(const Message& msg)
{
    transport_->send(msg);
}

ConnectionState TlsClient::state() const
{
    return transport_->state();
}

void TlsClient::setMessageHandler(std::shared_ptr<IMessageHandler> h)
{
    handler_ = std::move(h);
}

void TlsClient::setConnectionObserver(std::shared_ptr<IConnectionObserver> o)
{
    observer_ = std::move(o);
}

// ── Private ────────────────────────────────────────────────────────────────

void TlsClient::onStateChange(ConnectionState s)
{
    if (s == ConnectionState::Connected) {
        reconnect_.reset();

        // Start or restart heartbeat manager
        heartbeat_ = std::make_unique<HeartbeatManager>(
            config_,
            [this]() { sendHeartbeat(); },
            [this]() { onKeepaliveTimeout(); });
        heartbeat_->start();
    } else if (s == ConnectionState::Disconnected) {
        if (heartbeat_) heartbeat_->stop();
    }

    if (observer_) observer_->onStateChanged(s);
}

void TlsClient::onInternalMessage(const Message& msg)
{
    if (heartbeat_) heartbeat_->resetTimeout();

    // Transparently handle HeartbeatAck; forward everything else
    if (static_cast<MessageType>(msg.header.type) == MessageType::HeartbeatAck) {
        return; // internal only
    }

    if (handler_) handler_->onMessage(msg);
}

void TlsClient::sendHeartbeat()
{
    Message hb;
    hb.header.type     = static_cast<uint16_t>(MessageType::Heartbeat);
    hb.header.magic    = 0xDEADBEEF;
    hb.header.length   = 0;
    hb.header.checksum = 0;
    transport_->send(hb);
}

void TlsClient::onKeepaliveTimeout()
{
    if (observer_) observer_->onError("Keepalive timeout — reconnecting");
    transport_->disconnect();
    if (reconnect_.shouldRetry()) {
        reconnect_.recordAttempt();
        transport_->connect();
    }
}

} // namespace comm
