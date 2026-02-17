#include "ReconnectPolicy.hpp"
#include <algorithm>

namespace comm {

ReconnectPolicy::ReconnectPolicy(const ConnectionConfig& cfg)
    : cfg_(cfg)
{}

bool ReconnectPolicy::shouldRetry() const
{
    return cfg_.autoReconnect && (attempts_ < cfg_.maxReconnectRetries);
}

void ReconnectPolicy::recordAttempt()
{
    ++attempts_;
}

void ReconnectPolicy::reset()
{
    attempts_ = 0;
}

std::chrono::milliseconds ReconnectPolicy::nextDelay() const
{
    // Exponential backoff: base * 2^attempt, capped at 60 s
    const long baseMs  = cfg_.reconnectDelay.count() * 1000L;
    const long factor  = 1L << std::min(attempts_, 6u);  // max 64x
    const long delayMs = std::min(baseMs * factor, 60000L);
    return std::chrono::milliseconds(delayMs);
}

} // namespace comm
