#include "AsioTlsClient.hpp"
#include "TlsSession.hpp"
#include "SslContextFactory.hpp"
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <thread>
#include <iostream>

namespace comm::transport {

namespace asio = boost::asio;

// ── Pimpl ──────────────────────────────────────────────────────────────────
struct AsioTlsClient::Impl {
    asio::io_context                        ioc;
    std::shared_ptr<asio::ssl::context>     sslCtx;
    asio::executor_work_guard<asio::io_context::executor_type> work;
    std::thread                             ioThread;

    explicit Impl(const ConnectionConfig& cfg)
        : work(asio::make_work_guard(ioc))
        , sslCtx(SslContextFactory::createClientContext(cfg))
    {}
};

// ── Construction / Destruction ─────────────────────────────────────────────
AsioTlsClient::AsioTlsClient(const ConnectionConfig& cfg)
    : config_(cfg)
    , impl_(std::make_unique<Impl>(cfg))
{
    impl_->ioThread = std::thread([this]() {
        impl_->ioc.run();
    });
}

AsioTlsClient::~AsioTlsClient()
{
    disconnect();
    impl_->work.reset();
    if (impl_->ioThread.joinable())
        impl_->ioThread.join();
}

// ── Public API ─────────────────────────────────────────────────────────────
void AsioTlsClient::connect()
{
    shutdown_ = false;
    reconnectAttempts_ = 0;
    asio::post(impl_->ioc, [this]() { asyncConnect(); });
}

void AsioTlsClient::disconnect()
{
    shutdown_ = true;
    if (session_) {
        session_->close();
        session_.reset();
    }
    setState(ConnectionState::Disconnected);
}

void AsioTlsClient::send(const Message& msg)
{
    if (session_)
        session_->send(msg);
}

ConnectionState AsioTlsClient::state() const
{
    return state_.load();
}

// ── Internals ──────────────────────────────────────────────────────────────
void AsioTlsClient::setState(ConnectionState s)
{
    state_ = s;
    if (onState_) onState_(s);
}

void AsioTlsClient::asyncConnect()
{
    if (shutdown_) return;
    setState(reconnectAttempts_ > 0
             ? ConnectionState::Reconnecting
             : ConnectionState::Connecting);

    auto resolver = std::make_shared<asio::ip::tcp::resolver>(impl_->ioc);
    resolver->async_resolve(config_.host, std::to_string(config_.port),
        [this, resolver](const boost::system::error_code& ec,
                         asio::ip::tcp::resolver::results_type results) {
            if (ec) {
                if (onError_) onError_("Resolve failed: " + ec.message());
                scheduleReconnect();
                return;
            }

            auto rawSocket = std::make_unique<asio::ip::tcp::socket>(impl_->ioc);
            auto* rawPtr   = rawSocket.get();

            asio::async_connect(*rawPtr, results,
                [this, sock = std::move(rawSocket)](
                        const boost::system::error_code& ec2,
                        const asio::ip::tcp::endpoint&) mutable {
                    if (ec2) {
                        if (onError_) onError_("Connect failed: " + ec2.message());
                        scheduleReconnect();
                        return;
                    }

                    // Enable TCP keepalive
                    sock->set_option(asio::socket_base::keep_alive(true));

                    // Wrap in TLS stream
                    auto tlsSock = std::make_unique<TlsSocket>(
                        std::move(*sock), *impl_->sslCtx);

                    session_ = std::make_shared<TlsSession>(
                        std::move(tlsSock),
                        [this](const Message& m) { if (onMessage_) onMessage_(m); },
                        [this]() {
                            setState(ConnectionState::Disconnected);
                            scheduleReconnect();
                        },
                        [this](const std::string& e) {
                            if (onError_) onError_(e);
                        });

                    session_->startAsClient();
                    reconnectAttempts_ = 0;
                    setState(ConnectionState::Connected);
                });
        });
}

void AsioTlsClient::scheduleReconnect()
{
    if (shutdown_) return;
    if (!config_.autoReconnect) return;
    if (reconnectAttempts_ >= config_.maxReconnectRetries) {
        if (onError_) onError_("Max reconnect attempts reached");
        setState(ConnectionState::Disconnected);
        return;
    }

    ++reconnectAttempts_;
    // Exponential backoff capped at 60 s
    auto delaySec = std::min(
        config_.reconnectDelay.count() * static_cast<long>(reconnectAttempts_),
        60L);

    auto timer = std::make_shared<asio::steady_timer>(impl_->ioc);
    timer->expires_after(std::chrono::seconds(delaySec));
    timer->async_wait([this, timer](const boost::system::error_code& ec) {
        if (!ec && !shutdown_)
            asyncConnect();
    });
}

} // namespace comm::transport
