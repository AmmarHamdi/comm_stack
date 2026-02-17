#pragma once

namespace comm {

enum class ConnectionState {
    Disconnected,
    Connecting,
    Connected,
    Reconnecting,
    Shutdown
};

} // namespace comm
