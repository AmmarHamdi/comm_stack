#include "SslContextFactory.hpp"
#include <boost/asio/ssl/context.hpp>
#include <stdexcept>

namespace comm::transport {

namespace ssl = boost::asio::ssl;

std::shared_ptr<ssl::context>
SslContextFactory::createClientContext(const ConnectionConfig& cfg)
{
    auto ctx = std::make_shared<ssl::context>(ssl::context::tls_client);

    ctx->set_options(
        ssl::context::default_workarounds |
        ssl::context::no_sslv2            |
        ssl::context::no_sslv3            |
        ssl::context::no_tlsv1            |
        ssl::context::no_tlsv1_1          |
        ssl::context::single_dh_use);

    if (cfg.verifyPeer) {
        ctx->set_verify_mode(ssl::verify_peer | ssl::verify_fail_if_no_peer_cert);
        if (!cfg.caFile.empty())
            ctx->load_verify_file(cfg.caFile);
    } else {
        ctx->set_verify_mode(ssl::verify_none);
    }

    if (!cfg.certFile.empty()) ctx->use_certificate_chain_file(cfg.certFile);
    if (!cfg.keyFile.empty())  ctx->use_private_key_file(cfg.keyFile, ssl::context::pem);

    return ctx;
}

std::shared_ptr<ssl::context>
SslContextFactory::createServerContext(const ConnectionConfig& cfg)
{
    auto ctx = std::make_shared<ssl::context>(ssl::context::tls_server);

    ctx->set_options(
        ssl::context::default_workarounds |
        ssl::context::no_sslv2            |
        ssl::context::no_sslv3            |
        ssl::context::no_tlsv1            |
        ssl::context::no_tlsv1_1          |
        ssl::context::single_dh_use);

    if (cfg.certFile.empty() || cfg.keyFile.empty())
        throw std::runtime_error("Server requires certFile and keyFile in ConnectionConfig");

    ctx->use_certificate_chain_file(cfg.certFile);
    ctx->use_private_key_file(cfg.keyFile, ssl::context::pem);

    if (!cfg.caFile.empty()) {
        ctx->load_verify_file(cfg.caFile);
        ctx->set_verify_mode(ssl::verify_peer | ssl::verify_fail_if_no_peer_cert);
    }

    return ctx;
}

} // namespace comm::transport
