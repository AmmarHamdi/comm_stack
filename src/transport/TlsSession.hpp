#pragma once
#include "api/Message.hpp"
#include "message/MessageFramer.hpp"
#include <memory>
#include <functional>
#include <vector>
#include <deque>
#include <cstdint>
#include <atomic>

// Forward-declare Boost types — keeps them out of public headers
namespace boost { namespace asio {
    class io_context;
    namespace ip { namespace tcp { class socket; } }
    namespace ssl { template<class> class stream; }
} }

namespace comm::transport {

using TlsSocket = boost::asio::ssl::stream<boost::asio::ip::tcp::socket>;

/**
 * Represents a single authenticated TLS connection.
 * Shared ownership via shared_ptr; kept alive by outstanding async ops.
 */
class TlsSession : public std::enable_shared_from_this<TlsSession> {
public:
    using MessageCallback = std::function<void(const Message&)>;
    using CloseCallback   = std::function<void()>;
    using ErrorCallback   = std::function<void(const std::string&)>;

    TlsSession(std::unique_ptr<TlsSocket> socket,
               MessageCallback onMsg,
               CloseCallback   onClose,
               ErrorCallback   onError);

    /// Begin handshake then start the async read loop
    void startAsServer();
    void startAsClient();

    void send(const Message& msg);
    void close();

private:
    void doHandshake(boost::asio::ssl::stream_base::handshake_type type);
    void asyncReadHeader();
    void asyncReadPayload(uint32_t payloadLen);
    void doWrite();

    std::unique_ptr<TlsSocket>         socket_;
    MessageFramer                      framer_;
    std::vector<uint8_t>               readBuf_;
    std::deque<std::vector<uint8_t>>   writeQueue_;
    bool                               writing_ = false;
    std::atomic<bool>                  closed_{false};

    MessageCallback onMessage_;
    CloseCallback   onClose_;
    ErrorCallback   onError_;
};

} // namespace comm::transport
