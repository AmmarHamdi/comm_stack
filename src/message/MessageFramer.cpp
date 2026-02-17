#include "MessageFramer.hpp"
#include "MessageSerializer.hpp"
#include "MessageValidator.hpp"
#include <stdexcept>
#include <cstring>

#ifdef _WIN32
#  include <winsock2.h>
#else
#  include <arpa/inet.h>
#endif

namespace comm {

MessageFramer::MessageFramer(MessageCallback cb)
    : callback_(std::move(cb))
{}

void MessageFramer::feed(const uint8_t* data, size_t len)
{
    buffer_.insert(buffer_.end(), data, data + len);

    while (true) {
        if (state_ == State::AwaitingHeader) {
            if (buffer_.size() < HeaderSize) break;
            tryParseHeader();
        }
        if (state_ == State::AwaitingPayload) {
            if (buffer_.size() < pending_.length) break;
            tryParsePayload();
        }
    }
}

void MessageFramer::tryParseHeader()
{
    std::memcpy(&pending_, buffer_.data(), HeaderSize);

    // Convert from network byte order
    pending_.magic    = ntohl(pending_.magic);
    pending_.type     = ntohs(pending_.type);
    pending_.length   = ntohl(pending_.length);
    pending_.checksum = ntohl(pending_.checksum);
    pending_.sequence = ntohl(pending_.sequence);

    // Consume header bytes
    buffer_.erase(buffer_.begin(), buffer_.begin() + HeaderSize);
    state_ = State::AwaitingPayload;
}

void MessageFramer::tryParsePayload()
{
    Message msg;
    msg.header  = pending_;
    msg.payload.assign(buffer_.begin(), buffer_.begin() + pending_.length);
    buffer_.erase(buffer_.begin(), buffer_.begin() + pending_.length);
    state_ = State::AwaitingHeader;

    if (MessageValidator::validate(msg)) {
        callback_(std::move(msg));
    }
    // Invalid messages are silently dropped; log in production
}

std::vector<uint8_t> MessageFramer::frame(const Message& msg)
{
    return MessageSerializer::serialize(msg);
}

} // namespace comm
