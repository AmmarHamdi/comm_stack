#pragma once
#include "api/ConnectionConfig.hpp"
#include "api/Message.hpp"
#include "api/IServer.hpp"
#include "TlsSession.hpp"
#include <functional>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>

namespace comm::transport {

class AsioTlsServer {
public:
    using MessageCallback = std::function<void(comm::SessionId, const Message&)>;
    using ConnectCallback = std::function<void(comm::SessionId)>;
    using CloseCallback   = std::function<void(comm::SessionId)>;
    using ErrorCallback   = std::function<void(const std::string&)>;

    explicit AsioTlsServer(const ConnectionConfig& cfg);
    ~AsioTlsServer();

    AsioTlsServer(const AsioTlsServer&) = delete;
    AsioTlsServer& operator=(const AsioTlsServer&) = delete;

    void start();
    void stop();
    void send(comm::SessionId id, const Message& msg);
    void broadcast(const Message& msg);

    void setMessageCallback(MessageCallback cb)  { onMessage_ = std::move(cb); }
    void setConnectCallback(ConnectCallback cb)   { onConnect_ = std::move(cb); }
    void setCloseCallback(CloseCallback cb)       { onClose_   = std::move(cb); }
    void setErrorCallback(ErrorCallback cb)       { onError_   = std::move(cb); }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    ConnectionConfig config_;
    std::unordered_map<comm::SessionId, std::shared_ptr<TlsSession>> sessions_;
    std::mutex sessionsMtx_;
    std::atomic<comm::SessionId> nextSessionId_{1};

    MessageCallback onMessage_;
    ConnectCallback onConnect_;
    CloseCallback   onClose_;
    ErrorCallback   onError_;

    void asyncAccept();
    void removeSession(comm::SessionId id);
};

} // namespace comm::transport
