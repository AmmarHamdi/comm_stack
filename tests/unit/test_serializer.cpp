#include <gtest/gtest.h>
#include "message/MessageSerializer.hpp"

using namespace comm;

TEST(MessageSerializerTest, CRC32KnownValue)
{
    const uint8_t data[] = {'1','2','3','4','5','6','7','8','9'};
    uint32_t crc = MessageSerializer::computeCrc32(data, sizeof(data));
    // CRC32 of "123456789" is 0xCBF43926
    EXPECT_EQ(crc, 0xCBF43926u);
}

TEST(MessageSerializerTest, SerializeDeserializeRoundTrip)
{
    Message original;
    original.header.magic    = 0xDEADBEEF;
    original.header.type     = static_cast<uint16_t>(MessageType::Data);
    original.header.sequence = 99;
    original.payload         = {10, 20, 30, 40};
    original.header.length   = 4;
    original.header.checksum = MessageSerializer::computeCrc32(
        original.payload.data(), original.payload.size());

    auto bytes = MessageSerializer::serialize(original);

    // Extract header from bytes
    MessageHeader rawHdr{};
    std::memcpy(&rawHdr, bytes.data(), sizeof(rawHdr));
    std::vector<uint8_t> payload(bytes.begin() + sizeof(rawHdr), bytes.end());

    Message restored = MessageSerializer::deserialize(rawHdr, std::move(payload));

    EXPECT_EQ(restored.header.magic,    original.header.magic);
    EXPECT_EQ(restored.header.type,     original.header.type);
    EXPECT_EQ(restored.header.sequence, original.header.sequence);
    EXPECT_EQ(restored.header.checksum, original.header.checksum);
    EXPECT_EQ(restored.payload,         original.payload);
}
