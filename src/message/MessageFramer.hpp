#pragma once
#include "api/Message.hpp"
#include <vector>
#include <functional>
#include <cstdint>

namespace comm {

/**
 * Handles stream-to-message framing using a length-prefix protocol:
 *   [MessageHeader (fixed size)] [payload (header.length bytes)]
 *
 * Feed raw bytes from the network via feed(). Complete messages are
 * delivered via the callback supplied at construction.
 *
 * frame() serialises a Message into a flat byte buffer ready to send.
 */
class MessageFramer {
public:
    static constexpr size_t HeaderSize = sizeof(MessageHeader);

    using MessageCallback = std::function<void(Message)>;

    explicit MessageFramer(MessageCallback cb);

    /// Feed raw bytes received from the network
    void feed(const uint8_t* data, size_t len);

    /// Serialise a Message into a send buffer (network byte order, CRC set)
    static std::vector<uint8_t> frame(const Message& msg);

private:
    enum class State { AwaitingHeader, AwaitingPayload };

    State                state_   = State::AwaitingHeader;
    std::vector<uint8_t> buffer_;
    MessageHeader        pending_ = {};
    MessageCallback      callback_;

    void tryParseHeader();
    void tryParsePayload();
};

} // namespace comm
