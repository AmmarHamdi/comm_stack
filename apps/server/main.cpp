#include <cxxopts.hpp>
#include "IServer.hpp"
#include "IMessageHandler.hpp"
#include "IConnectionObserver.hpp"
#include "ConnectionConfig.hpp"
#include "Message.hpp"
#include "comm/TlsServer.hpp"
#include <iostream>
#include <thread>
#include <csignal>
#include <atomic>

namespace {
    std::atomic<bool> g_running{true};
    comm::IServer*    g_server = nullptr;
}

class ServerObserver : public comm::IConnectionObserver {
public:
    void onStateChanged(comm::ConnectionState s) override {
        const char* names[] = {"Disconnected","Connecting","Connected","Reconnecting","Shutdown"};
        std::cout << "[Session] " << names[static_cast<int>(s)] << "\n";
    }
    void onError(const std::string& e) override {
        std::cerr << "[Error] " << e << "\n";
    }
};

class ServerHandler : public comm::IMessageHandler {
public:
    ServerHandler(comm::IServer* srv) : server_(srv) {}

    void onMessage(const comm::Message& msg) override {
        std::cout << "[Received] type=0x" << std::hex << msg.header.type
                  << " len=" << std::dec << msg.payload.size() << "\n";

        // Echo back
        comm::Message echo = msg;
        // In a real server you'd track session ids; simplified here
        server_->broadcast(echo);
    }

private:
    comm::IServer* server_;
};

int main(int argc, char** argv)
{
    cxxopts::Options opts("comm_server", "Secure TLS server");
    opts.add_options()
        ("p,port",     "Listen port",           cxxopts::value<uint16_t>()->default_value("8443"))
        ("c,cert",     "Server certificate",    cxxopts::value<std::string>()->default_value("server.crt"))
        ("k,key",      "Server private key",    cxxopts::value<std::string>()->default_value("server.key"))
        ("a,ca",       "CA certificate",        cxxopts::value<std::string>()->default_value("ca.crt"))
        ("i,interval", "Heartbeat interval (s)",cxxopts::value<int>()->default_value("15"))
        ("t,timeout",  "Keepalive timeout (s)", cxxopts::value<int>()->default_value("60"))
        ("help",       "Print help");

    auto result = opts.parse(argc, argv);
    if (result.count("help")) {
        std::cout << opts.help() << "\n";
        return 0;
    }

    comm::ConnectionConfig cfg;
    cfg.port              = result["port"].as<uint16_t>();
    cfg.certFile          = result["cert"].as<std::string>();
    cfg.keyFile           = result["key"].as<std::string>();
    cfg.caFile            = result["ca"].as<std::string>();
    cfg.heartbeatInterval = std::chrono::seconds(result["interval"].as<int>());
    cfg.keepaliveTimeout  = std::chrono::seconds(result["timeout"].as<int>());

    auto server   = std::make_unique<comm::TlsServer>(cfg);
    auto observer = std::make_shared<ServerObserver>();
    auto handler  = std::make_shared<ServerHandler>(server.get());

    server->setConnectionObserver(observer);
    server->setMessageHandler(handler);

    g_server = server.get();

    std::signal(SIGINT,  [](int) { g_running = false; });
    std::signal(SIGTERM, [](int) { g_running = false; });

    std::cout << "Server listening on port " << cfg.port << "\n";
    server->start();

    while (g_running)
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

    std::cout << "Shutting down server...\n";
    server->stop();
    return 0;
}
