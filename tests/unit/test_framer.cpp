#include <gtest/gtest.h>
#include "message/MessageFramer.hpp"
#include "message/MessageSerializer.hpp"

using namespace comm;

TEST(MessageFramerTest, RoundTripSingleMessage)
{
    std::vector<Message> received;
    MessageFramer framer([&](Message m) { received.push_back(std::move(m)); });

    Message msg;
    msg.header.magic    = 0xDEADBEEF;
    msg.header.type     = static_cast<uint16_t>(MessageType::Data);
    msg.header.sequence = 42;
    const std::string text = "hello world";
    msg.payload.assign(text.begin(), text.end());
    msg.header.length   = static_cast<uint32_t>(msg.payload.size());
    msg.header.checksum = MessageSerializer::computeCrc32(msg.payload.data(), msg.payload.size());

    auto buf = MessageFramer::frame(msg);
    framer.feed(buf.data(), buf.size());

    ASSERT_EQ(received.size(), 1u);
    EXPECT_EQ(received[0].header.sequence, 42u);
    EXPECT_EQ(received[0].payload.size(), text.size());
    EXPECT_EQ(std::string(received[0].payload.begin(), received[0].payload.end()), text);
}

TEST(MessageFramerTest, ChunkedDelivery)
{
    std::vector<Message> received;
    MessageFramer framer([&](Message m) { received.push_back(std::move(m)); });

    Message msg;
    msg.header.magic    = 0xDEADBEEF;
    msg.header.type     = static_cast<uint16_t>(MessageType::Data);
    msg.header.sequence = 1;
    msg.payload         = {1, 2, 3, 4, 5};
    msg.header.length   = 5;
    msg.header.checksum = MessageSerializer::computeCrc32(msg.payload.data(), msg.payload.size());

    auto buf = MessageFramer::frame(msg);

    // Feed in 1-byte chunks
    for (size_t i = 0; i < buf.size(); ++i)
        framer.feed(&buf[i], 1);

    ASSERT_EQ(received.size(), 1u);
}

TEST(MessageFramerTest, EmptyPayloadMessage)
{
    std::vector<Message> received;
    MessageFramer framer([&](Message m) { received.push_back(std::move(m)); });

    Message msg;
    msg.header.magic    = 0xDEADBEEF;
    msg.header.type     = static_cast<uint16_t>(MessageType::Heartbeat);
    msg.header.sequence = 0;
    msg.header.length   = 0;
    msg.header.checksum = 0;

    auto buf = MessageFramer::frame(msg);
    framer.feed(buf.data(), buf.size());

    ASSERT_EQ(received.size(), 1u);
    EXPECT_TRUE(received[0].payload.empty());
}
