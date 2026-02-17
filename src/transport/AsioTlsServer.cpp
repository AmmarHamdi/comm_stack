#include "AsioTlsServer.hpp"
#include "SslContextFactory.hpp"
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <thread>

namespace comm::transport {

namespace asio = boost::asio;

struct AsioTlsServer::Impl {
    asio::io_context                       ioc;
    std::shared_ptr<asio::ssl::context>    sslCtx;
    asio::ip::tcp::acceptor                acceptor;
    asio::executor_work_guard<asio::io_context::executor_type> work;
    std::thread                            ioThread;

    explicit Impl(const ConnectionConfig& cfg)
        : sslCtx(SslContextFactory::createServerContext(cfg))
        , acceptor(ioc)
        , work(asio::make_work_guard(ioc))
    {}
};

AsioTlsServer::AsioTlsServer(const ConnectionConfig& cfg)
    : config_(cfg)
    , impl_(std::make_unique<Impl>(cfg))
{}

AsioTlsServer::~AsioTlsServer()
{
    stop();
}

void AsioTlsServer::start()
{
    asio::ip::tcp::endpoint ep(asio::ip::tcp::v4(), config_.port);
    impl_->acceptor.open(ep.protocol());
    impl_->acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true));
    impl_->acceptor.bind(ep);
    impl_->acceptor.listen();

    asyncAccept();

    impl_->ioThread = std::thread([this]() {
        impl_->ioc.run();
    });
}

void AsioTlsServer::stop()
{
    impl_->acceptor.close();
    {
        std::lock_guard<std::mutex> lk(sessionsMtx_);
        for (auto& [id, s] : sessions_)
            s->close();
        sessions_.clear();
    }
    impl_->work.reset();
    if (impl_->ioThread.joinable())
        impl_->ioThread.join();
}

void AsioTlsServer::send(comm::SessionId id, const Message& msg)
{
    std::lock_guard<std::mutex> lk(sessionsMtx_);
    auto it = sessions_.find(id);
    if (it != sessions_.end())
        it->second->send(msg);
}

void AsioTlsServer::broadcast(const Message& msg)
{
    std::lock_guard<std::mutex> lk(sessionsMtx_);
    for (auto& [id, s] : sessions_)
        s->send(msg);
}

void AsioTlsServer::asyncAccept()
{
    impl_->acceptor.async_accept(
        [this](const boost::system::error_code& ec,
               asio::ip::tcp::socket rawSocket) {
            if (ec) {
                if (ec != asio::error::operation_aborted && onError_)
                    onError_("Accept error: " + ec.message());
                return;
            }

            rawSocket.set_option(asio::socket_base::keep_alive(true));

            const comm::SessionId sid = nextSessionId_++;
            auto tlsSock = std::make_unique<TlsSocket>(
                std::move(rawSocket), *impl_->sslCtx);

            auto session = std::make_shared<TlsSession>(
                std::move(tlsSock),
                [this, sid](const Message& m) {
                    if (onMessage_) onMessage_(sid, m);
                },
                [this, sid]() { removeSession(sid); },
                [this](const std::string& e) {
                    if (onError_) onError_(e);
                });

            {
                std::lock_guard<std::mutex> lk(sessionsMtx_);
                sessions_[sid] = session;
            }
            session->startAsServer();
            if (onConnect_) onConnect_(sid);

            asyncAccept(); // loop
        });
}

void AsioTlsServer::removeSession(comm::SessionId id)
{
    {
        std::lock_guard<std::mutex> lk(sessionsMtx_);
        sessions_.erase(id);
    }
    if (onClose_) onClose_(id);
}

} // namespace comm::transport
