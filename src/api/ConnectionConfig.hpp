#pragma once
#include <string>
#include <chrono>

namespace comm {

struct ConnectionConfig {
    std::string host;
    uint16_t    port                    = 443;
    std::string certFile;
    std::string keyFile;
    std::string caFile;
    bool        verifyPeer              = true;

    std::chrono::seconds heartbeatInterval   = std::chrono::seconds{15};
    std::chrono::seconds keepaliveTimeout    = std::chrono::seconds{60};
    bool                 autoReconnect       = true;
    std::chrono::seconds reconnectDelay      = std::chrono::seconds{5};
    uint32_t             maxReconnectRetries = 10;
};

} // namespace comm
