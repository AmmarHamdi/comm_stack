#pragma once
#include "api/ConnectionConfig.hpp"
#include <chrono>
#include <cstdint>

namespace comm {

/**
 * Stateful reconnect policy with capped exponential backoff.
 */
class ReconnectPolicy {
public:
    explicit ReconnectPolicy(const ConnectionConfig& cfg);

    bool shouldRetry() const;
    void recordAttempt();
    void reset();
    std::chrono::milliseconds nextDelay() const;

private:
    const ConnectionConfig& cfg_;
    uint32_t                attempts_ = 0;
};

} // namespace comm
