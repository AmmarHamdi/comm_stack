#pragma once
#include "api/ConnectionConfig.hpp"
#include <memory>

// Forward-declare to avoid leaking Boost headers into callers
namespace boost { namespace asio { namespace ssl { class context; } } }

namespace comm::transport {

class SslContextFactory {
public:
    static std::shared_ptr<boost::asio::ssl::context>
        createClientContext(const ConnectionConfig& cfg);

    static std::shared_ptr<boost::asio::ssl::context>
        createServerContext(const ConnectionConfig& cfg);
};

} // namespace comm::transport
