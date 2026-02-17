#pragma once
#include "api/ConnectionConfig.hpp"
#include "api/Message.hpp"
#include "api/ConnectionState.hpp"
#include <functional>
#include <memory>
#include <atomic>

namespace comm::transport {

class TlsSession;

class AsioTlsClient {
public:
    using MessageCallback = std::function<void(const Message&)>;
    using StateCallback   = std::function<void(ConnectionState)>;
    using ErrorCallback   = std::function<void(const std::string&)>;

    explicit AsioTlsClient(const ConnectionConfig& cfg);
    ~AsioTlsClient();

    // Non-copyable, non-movable (owns io_context thread)
    AsioTlsClient(const AsioTlsClient&) = delete;
    AsioTlsClient& operator=(const AsioTlsClient&) = delete;

    void connect();
    void disconnect();
    void send(const Message& msg);
    ConnectionState state() const;

    void setMessageCallback(MessageCallback cb) { onMessage_ = std::move(cb); }
    void setStateCallback(StateCallback cb)     { onState_   = std::move(cb); }
    void setErrorCallback(ErrorCallback cb)     { onError_   = std::move(cb); }

private:
    // Pimpl keeps all Boost types out of this header
    struct Impl;
    std::unique_ptr<Impl> impl_;

    ConnectionConfig             config_;
    std::shared_ptr<TlsSession>  session_;
    std::atomic<ConnectionState> state_{ConnectionState::Disconnected};
    std::atomic<bool>            shutdown_{false};
    uint32_t                     reconnectAttempts_ = 0;

    MessageCallback onMessage_;
    StateCallback   onState_;
    ErrorCallback   onError_;

    void asyncConnect();
    void scheduleReconnect();
    void setState(ConnectionState s);
};

} // namespace comm::transport
