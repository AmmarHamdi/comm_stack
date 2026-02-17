#include <cxxopts.hpp>
#include "IClient.hpp"
#include "IMessageHandler.hpp"
#include "IConnectionObserver.hpp"
#include "ConnectionConfig.hpp"
#include "Message.hpp"
#include "comm/TlsClient.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <csignal>
#include <atomic>

namespace {
    std::atomic<bool> g_running{true};
}

// ── Example observer ────────────────────────────────────────────────────────
class MyObserver : public comm::IConnectionObserver {
public:
    void onStateChanged(comm::ConnectionState s) override {
        const char* names[] = {"Disconnected","Connecting","Connected","Reconnecting","Shutdown"};
        std::cout << "[State] " << names[static_cast<int>(s)] << "\n";
    }
    void onError(const std::string& e) override {
        std::cerr << "[Error] " << e << "\n";
    }
};

// ── Example handler ─────────────────────────────────────────────────────────
class MyHandler : public comm::IMessageHandler {
public:
    void onMessage(const comm::Message& msg) override {
        std::cout << "[Message] type=0x" << std::hex << msg.header.type
                  << " seq=" << std::dec << msg.header.sequence
                  << " len=" << msg.payload.size() << "\n";
    }
};

int main(int argc, char** argv)
{
    cxxopts::Options opts("comm_client", "Secure TLS client");
    opts.add_options()
        ("h,host",      "Server hostname",       cxxopts::value<std::string>()->default_value("127.0.0.1"))
        ("p,port",      "Server port",           cxxopts::value<uint16_t>()->default_value("8443"))
        ("c,cert",      "Client certificate",    cxxopts::value<std::string>()->default_value(""))
        ("k,key",       "Client private key",    cxxopts::value<std::string>()->default_value(""))
        ("a,ca",        "CA certificate",        cxxopts::value<std::string>()->default_value("ca.crt"))
        ("i,interval",  "Heartbeat interval (s)",cxxopts::value<int>()->default_value("15"))
        ("t,timeout",   "Keepalive timeout (s)", cxxopts::value<int>()->default_value("60"))
        ("help",        "Print help");

    auto result = opts.parse(argc, argv);
    if (result.count("help")) {
        std::cout << opts.help() << "\n";
        return 0;
    }

    comm::ConnectionConfig cfg;
    cfg.host              = result["host"].as<std::string>();
    cfg.port              = result["port"].as<uint16_t>();
    cfg.certFile          = result["cert"].as<std::string>();
    cfg.keyFile           = result["key"].as<std::string>();
    cfg.caFile            = result["ca"].as<std::string>();
    cfg.heartbeatInterval = std::chrono::seconds(result["interval"].as<int>());
    cfg.keepaliveTimeout  = std::chrono::seconds(result["timeout"].as<int>());
    cfg.autoReconnect     = true;

    std::signal(SIGINT, [](int) { g_running = false; });

    auto client   = std::make_unique<comm::TlsClient>(cfg);
    auto observer = std::make_shared<MyObserver>();
    auto handler  = std::make_shared<MyHandler>();

    client->setConnectionObserver(observer);
    client->setMessageHandler(handler);
    client->connect();

    uint32_t seq = 0;
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(5));

        if (client->state() == comm::ConnectionState::Connected) {
            // Send a sample data message
            comm::Message msg;
            msg.header.magic    = 0xDEADBEEF;
            msg.header.type     = static_cast<uint16_t>(comm::MessageType::Data);
            msg.header.sequence = ++seq;
            const std::string text = "Hello from client!";
            msg.payload.assign(text.begin(), text.end());
            msg.header.length   = static_cast<uint32_t>(msg.payload.size());
            client->send(msg);
        }
    }

    client->disconnect();
    std::cout << "Client shut down.\n";
    return 0;
}
