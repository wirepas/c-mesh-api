// Tests of the reassembly of the fragmented packets: no device needed
#include <cstring>
#include <vector>

#include <gtest/gtest.h>

extern "C" {
#include "reassembly.h"
}

namespace
{
constexpr uint32_t SRC = 1234;
constexpr uint8_t GUARD = 0xA5;

// Return the full size of the packet, 0 if it is not complete
size_t add_fragment(uint16_t id, size_t offset, std::vector<uint8_t> bytes, bool last)
{
    reassembly_fragment_t frag = {};
    frag.src_add = SRC;
    frag.packet_id = id;
    frag.size = bytes.size();
    frag.offset = offset;
    frag.last_fragment = last;
    frag.bytes = bytes.data();

    size_t full_size = 0;
    EXPECT_TRUE(reassembly_add_fragment(&frag, &full_size));
    return full_size;
}

void expect_id_is_usable(uint16_t id)
{
    EXPECT_TRUE(reassembly_is_queue_empty());
    ASSERT_EQ(3u, add_fragment(id, 0, {7, 8, 9}, true));

    std::vector<uint8_t> buffer(3);
    size_t size = buffer.size();
    ASSERT_TRUE(reassembly_get_full_message(SRC, id, buffer.data(), &size));
    EXPECT_EQ((std::vector<uint8_t>{7, 8, 9}), buffer);
    EXPECT_TRUE(reassembly_is_queue_empty());
}
} // namespace

TEST(ReassemblyTest, fragmentsOutOfOrderAreReassembled)
{
    EXPECT_EQ(0u, add_fragment(1, 4, {5, 6}, true));
    EXPECT_EQ(0u, add_fragment(1, 2, {3, 4}, false));
    ASSERT_EQ(6u, add_fragment(1, 0, {1, 2}, false));

    std::vector<uint8_t> buffer(6);
    size_t size = buffer.size();
    ASSERT_TRUE(reassembly_get_full_message(SRC, 1, buffer.data(), &size));
    EXPECT_EQ(6u, size);
    EXPECT_EQ((std::vector<uint8_t>{1, 2, 3, 4, 5, 6}), buffer);
    EXPECT_TRUE(reassembly_is_queue_empty());
}

TEST(ReassemblyTest, packetWithFragmentOutOfBoundsIsDropped)
{
    // Two "last" fragments: the sum of the sizes is the full size of the second
    // one, but the first one ends after it
    EXPECT_EQ(0u, add_fragment(2, 20, std::vector<uint8_t>(4, 0x11), true));
    ASSERT_EQ(8u, add_fragment(2, 4, std::vector<uint8_t>(4, 0x22), true));

    std::vector<uint8_t> buffer(32, GUARD);
    size_t size = 8;
    EXPECT_FALSE(reassembly_get_full_message(SRC, 2, buffer.data(), &size));
    EXPECT_EQ(0u, size);
    EXPECT_EQ(std::vector<uint8_t>(32, GUARD), buffer);

    expect_id_is_usable(2);
}

TEST(ReassemblyTest, packetBiggerThanTheBufferIsDropped)
{
    ASSERT_EQ(10u, add_fragment(3, 0, std::vector<uint8_t>(10, 0x11), true));

    std::vector<uint8_t> buffer(10, GUARD);
    size_t size = 9;
    EXPECT_FALSE(reassembly_get_full_message(SRC, 3, buffer.data(), &size));
    EXPECT_EQ(0u, size);
    EXPECT_EQ(std::vector<uint8_t>(10, GUARD), buffer);

    expect_id_is_usable(3);
}
