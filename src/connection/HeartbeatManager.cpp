#include "HeartbeatManager.hpp"
#include <chrono>

namespace comm {

using namespace std::chrono;

HeartbeatManager::HeartbeatManager(const ConnectionConfig& cfg,
                                   SendCallback    onSend,
                                   TimeoutCallback onTimeout)
    : cfg_(cfg)
    , onSend_(std::move(onSend))
    , onTimeout_(std::move(onTimeout))
{}

HeartbeatManager::~HeartbeatManager()
{
    stop();
}

void HeartbeatManager::start()
{
    if (running_.exchange(true)) return;
    resetTimeout();
    thread_ = std::thread([this]() { run(); });
}

void HeartbeatManager::stop()
{
    if (!running_.exchange(false)) return;
    if (thread_.joinable())
        thread_.join();
}

void HeartbeatManager::resetTimeout()
{
    auto now = duration_cast<milliseconds>(
        steady_clock::now().time_since_epoch()).count();
    lastReceivedMs_.store(now, std::memory_order_relaxed);
}

void HeartbeatManager::run()
{
    const auto heartbeatMs = duration_cast<milliseconds>(cfg_.heartbeatInterval);
    const auto timeoutMs   = duration_cast<milliseconds>(cfg_.keepaliveTimeout);
    const auto tickMs      = std::min(heartbeatMs, timeoutMs) / 4;

    auto lastSent = steady_clock::now();

    while (running_) {
        std::this_thread::sleep_for(tickMs);
        if (!running_) break;

        auto now = steady_clock::now();

        // Check keepalive timeout
        auto lastRcv = milliseconds(lastReceivedMs_.load(std::memory_order_relaxed));
        auto nowMs   = duration_cast<milliseconds>(now.time_since_epoch());
        if ((nowMs - lastRcv) >= timeoutMs) {
            if (onTimeout_) onTimeout_();
            // After timeout callback, stop — the caller should reconnect
            running_ = false;
            break;
        }

        // Send heartbeat on interval
        if ((now - lastSent) >= heartbeatMs) {
            lastSent = now;
            if (onSend_) onSend_();
        }
    }
}

} // namespace comm
