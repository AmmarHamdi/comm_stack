#include "TlsSession.hpp"
#include "message/MessageFramer.hpp"
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <iostream>

namespace comm::transport {

namespace asio = boost::asio;

TlsSession::TlsSession(std::unique_ptr<TlsSocket> socket,
                       MessageCallback onMsg,
                       CloseCallback   onClose,
                       ErrorCallback   onError)
    : socket_(std::move(socket))
    , framer_([this](Message m){ onMessage_(m); })
    , onMessage_(std::move(onMsg))
    , onClose_(std::move(onClose))
    , onError_(std::move(onError))
{
    readBuf_.resize(sizeof(MessageHeader));
}

void TlsSession::startAsServer()
{
    doHandshake(asio::ssl::stream_base::server);
}

void TlsSession::startAsClient()
{
    doHandshake(asio::ssl::stream_base::client);
}

void TlsSession::doHandshake(asio::ssl::stream_base::handshake_type type)
{
    auto self = shared_from_this();
    socket_->async_handshake(type, [self](const boost::system::error_code& ec) {
        if (ec) {
            self->onError_("TLS handshake failed: " + ec.message());
            return;
        }
        self->asyncReadHeader();
    });
}

void TlsSession::asyncReadHeader()
{
    if (closed_) return;
    auto self = shared_from_this();
    readBuf_.resize(sizeof(MessageHeader));

    asio::async_read(*socket_,
        asio::buffer(readBuf_.data(), sizeof(MessageHeader)),
        [self](const boost::system::error_code& ec, size_t) {
            if (ec) {
                if (!self->closed_)
                    self->onClose_();
                return;
            }
            // Feed header bytes into framer to determine payload length
            uint32_t payloadLen = 0;
            {
                MessageHeader hdr{};
                std::memcpy(&hdr, self->readBuf_.data(), sizeof(hdr));
                payloadLen = ntohl(hdr.length);
            }
            // Feed header into framer buffer then read payload
            self->asyncReadPayload(payloadLen);
        });
}

void TlsSession::asyncReadPayload(uint32_t payloadLen)
{
    if (closed_) return;
    auto self = shared_from_this();

    // We already have the header in readBuf_; resize to hold header+payload
    const size_t totalSize = sizeof(MessageHeader) + payloadLen;
    readBuf_.resize(totalSize);

    if (payloadLen == 0) {
        // No payload — feed directly
        self->framer_.feed(self->readBuf_.data(), sizeof(MessageHeader));
        self->asyncReadHeader();
        return;
    }

    asio::async_read(*socket_,
        asio::buffer(readBuf_.data() + sizeof(MessageHeader), payloadLen),
        [self, totalSize](const boost::system::error_code& ec, size_t) {
            if (ec) {
                if (!self->closed_)
                    self->onClose_();
                return;
            }
            self->framer_.feed(self->readBuf_.data(), totalSize);
            self->asyncReadHeader();
        });
}

void TlsSession::send(const Message& msg)
{
    if (closed_) return;
    auto buf = MessageFramer::frame(msg);

    // Post onto the io_context's strand (socket_ owns the executor)
    asio::post(socket_->get_executor(), [self = shared_from_this(),
                                         data = std::move(buf)]() mutable {
        self->writeQueue_.push_back(std::move(data));
        if (!self->writing_)
            self->doWrite();
    });
}

void TlsSession::doWrite()
{
    if (writeQueue_.empty()) { writing_ = false; return; }
    writing_ = true;
    auto self = shared_from_this();
    auto& front = writeQueue_.front();

    asio::async_write(*socket_, asio::buffer(front),
        [self](const boost::system::error_code& ec, size_t) {
            if (ec) {
                if (!self->closed_)
                    self->onError_("Write error: " + ec.message());
                return;
            }
            self->writeQueue_.pop_front();
            self->doWrite();
        });
}

void TlsSession::close()
{
    if (closed_.exchange(true)) return;
    boost::system::error_code ec;
    socket_->lowest_layer().shutdown(asio::ip::tcp::socket::shutdown_both, ec);
    socket_->lowest_layer().close(ec);
}

} // namespace comm::transport
