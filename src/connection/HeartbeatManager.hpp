#pragma once
#include "api/ConnectionConfig.hpp"
#include <functional>
#include <atomic>
#include <thread>
#include <chrono>

namespace comm {

/**
 * Manages periodic heartbeat sending and keepalive timeout detection.
 *
 * - Calls onSend() every heartbeatInterval
 * - Calls onTimeout() if no message received within keepaliveTimeout
 * - Call resetTimeout() on every received message to suppress false timeouts
 */
class HeartbeatManager {
public:
    using SendCallback    = std::function<void()>;
    using TimeoutCallback = std::function<void()>;

    HeartbeatManager(const ConnectionConfig& cfg,
                     SendCallback    onSend,
                     TimeoutCallback onTimeout);
    ~HeartbeatManager();

    void start();
    void stop();

    /// Reset the keepalive deadline; call on every received message
    void resetTimeout();

private:
    void run();

    const ConnectionConfig cfg_;
    SendCallback           onSend_;
    TimeoutCallback        onTimeout_;

    std::atomic<bool>     running_{false};
    std::atomic<int64_t>  lastReceivedMs_{0};  // epoch ms
    std::thread           thread_;
};

} // namespace comm
