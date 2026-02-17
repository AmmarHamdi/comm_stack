#include <gtest/gtest.h>
#include "connection/HeartbeatManager.hpp"
#include <atomic>
#include <chrono>
#include <thread>

using namespace comm;
using namespace std::chrono_literals;

TEST(HeartbeatManagerTest, SendsHeartbeatOnInterval)
{
    ConnectionConfig cfg;
    cfg.heartbeatInterval = 100ms;
    cfg.keepaliveTimeout  = 10s; // long timeout so it doesn't fire

    std::atomic<int> sendCount{0};
    std::atomic<int> timeoutCount{0};

    HeartbeatManager mgr(cfg,
        [&sendCount]() { ++sendCount; },
        [&timeoutCount]() { ++timeoutCount; });

    mgr.start();
    std::this_thread::sleep_for(350ms);
    mgr.stop();

    EXPECT_GE(sendCount.load(), 2);
    EXPECT_EQ(timeoutCount.load(), 0);
}

TEST(HeartbeatManagerTest, FiresTimeoutWhenNoReset)
{
    ConnectionConfig cfg;
    cfg.heartbeatInterval = 10s;  // long so it doesn't send
    cfg.keepaliveTimeout  = 100ms;

    std::atomic<int> timeoutCount{0};

    HeartbeatManager mgr(cfg,
        []() {},
        [&timeoutCount]() { ++timeoutCount; });

    mgr.start();
    std::this_thread::sleep_for(400ms);
    mgr.stop();

    EXPECT_GE(timeoutCount.load(), 1);
}

TEST(HeartbeatManagerTest, ResetPreventsTimeout)
{
    ConnectionConfig cfg;
    cfg.heartbeatInterval = 10s;
    cfg.keepaliveTimeout  = 150ms;

    std::atomic<int> timeoutCount{0};

    HeartbeatManager mgr(cfg,
        []() {},
        [&timeoutCount]() { ++timeoutCount; });

    mgr.start();
    // Keep resetting every 50 ms for 300 ms total
    for (int i = 0; i < 6; ++i) {
        std::this_thread::sleep_for(50ms);
        mgr.resetTimeout();
    }
    mgr.stop();

    EXPECT_EQ(timeoutCount.load(), 0);
}
