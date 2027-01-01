// Tests of the serial reception, with a simulated serial line: no device needed
#include <cstring>
#include <deque>
#include <vector>

#include <gtest/gtest.h>

extern "C" {
#include "slip.h"
#include "wpc_internal.h"
}

namespace
{
constexpr uint8_t SLIP_END = 0xC0;
constexpr uint8_t SLIP_ESC = 0xDB;
constexpr uint8_t GUARD = 0xA5;

std::deque<uint8_t> rx_line;
std::vector<uint8_t> tx_line;
// Size of the confirm simulated for each request, 0 to not answer
size_t confirm_size;

void receive_raw(const std::vector<uint8_t>& bytes)
{
    rx_line.push_back(SLIP_END);
    rx_line.insert(rx_line.end(), bytes.begin(), bytes.end());
    rx_line.push_back(SLIP_END);
}

std::vector<uint8_t> encode(std::vector<uint8_t> frame)
{
    std::vector<uint8_t> encoded(2 * frame.size() + 4);
    const int size = Slip_encode(frame.data(), frame.size(), encoded.data(), encoded.size());
    EXPECT_GT(size, 0);
    encoded.resize(size > 0 ? size : 0);
    return encoded;
}

void receive_frame(const std::vector<uint8_t>& frame)
{
    receive_raw(encode(frame));
}

int fake_read(unsigned char* c, unsigned int)
{
    if (rx_line.empty())
    {
        return 0;
    }
    *c = rx_line.front();
    rx_line.pop_front();
    return 1;
}

int fake_write(const unsigned char* buffer, unsigned int size)
{
    tx_line.assign(buffer, buffer + size);
    if (confirm_size > 0)
    {
        // 3 END symbols, then primitive id and frame id (never escaped in these tests)
        std::vector<uint8_t> confirm(confirm_size, 0x11);
        confirm[0] = tx_line[3] + SAP_CONFIRM_OFFSET;
        confirm[1] = tx_line[4];
        receive_frame(confirm);
    }
    return size;
}

class SlipTest : public testing::Test
{
protected:
    void SetUp() override
    {
        rx_line.clear();
        tx_line.clear();
        confirm_size = 0;
        ASSERT_EQ(0, Slip_init(fake_write, fake_read));
    }
};
} // namespace

TEST_F(SlipTest, frameWithOnlyEscapedBytesIsTransferred)
{
    // More than 255 bytes once encoded
    std::vector<uint8_t> frame(200, SLIP_END);
    std::vector<uint8_t> received(frame.size());

    ASSERT_EQ(0, Slip_send_buffer(frame.data(), frame.size()));
    rx_line.assign(tx_line.begin(), tx_line.end());

    ASSERT_EQ((int) frame.size(), Slip_get_buffer(received.data(), received.size(), 10));
    EXPECT_EQ(frame, received);
}

TEST_F(SlipTest, tooBigFrameIsRefused)
{
    for (size_t size : { 21, 22, 40 })
    {
        std::vector<uint8_t> received(20, GUARD);
        receive_frame(std::vector<uint8_t>(size, 0x11));

        EXPECT_EQ(WPC_INT_WRONG_BUFFER_SIZE, Slip_get_buffer(received.data(), received.size(), 10));
        EXPECT_EQ(std::vector<uint8_t>(20, GUARD), received);
    }

    // Next frame is received normally
    const std::vector<uint8_t> frame(20, 0x22);
    std::vector<uint8_t> received(20);
    receive_frame(frame);
    EXPECT_EQ(20, Slip_get_buffer(received.data(), received.size(), 10));
    EXPECT_EQ(frame, received);
}

TEST_F(SlipTest, tooBigFrameDoesNotWrap)
{
    // 256 bytes followed by a valid frame: with a size on 8 bits, only the
    // valid frame is seen
    std::vector<uint8_t> bytes(256, 0x11);
    for (uint8_t byte : encode({ 1, 2, 3, 4 }))
    {
        bytes.push_back(byte);
    }
    receive_raw(bytes);

    std::vector<uint8_t> received(200);
    EXPECT_LT(Slip_get_buffer(received.data(), received.size(), 10), 0);
}

TEST_F(SlipTest, frameWithoutCrcIsRefused)
{
    std::vector<uint8_t> one_byte = { 0x11 };
    EXPECT_EQ(WPC_INT_WRONG_CRC, Slip_decode(one_byte.data(), one_byte.size()));

    std::vector<uint8_t> only_escape = { SLIP_ESC };
    EXPECT_EQ(WPC_INT_WRONG_CRC, Slip_decode(only_escape.data(), only_escape.size()));
}

TEST_F(SlipTest, truncatedEscapeIsNotDecoded)
{
    // Valid frame, followed by an escape octet alone
    std::vector<uint8_t> encoded = encode({ 1, 2, 3, 4 });
    encoded.push_back(SLIP_ESC);
    // Exact size, to detect a read after the end with AddressSanitizer
    encoded.shrink_to_fit();

    EXPECT_EQ(4, Slip_decode(encoded.data(), encoded.size()));
}

TEST_F(SlipTest, confirmIsNotWrittenOutOfTheProvidedFrame)
{
    struct
    {
        wpc_frame_t confirm;
        uint8_t guard[8];
    } rx;
    wpc_frame_t request;

    // No exit() when the node doesn't answer
    WPC_Int_set_timeout_s_no_answer(0);

    request.primitive_id = MSAP_INDICATION_POLL_REQUEST;
    request.payload_length = 0;

    confirm_size = sizeof(wpc_frame_t);
    EXPECT_EQ(0, WPC_Int_send_request(&request, &rx.confirm));

    for (size_t extra : { 1, 2 })
    {
        memset(&rx, GUARD, sizeof(rx));
        confirm_size = sizeof(wpc_frame_t) + extra;
        EXPECT_EQ(WPC_INT_WRONG_BUFFER_SIZE, WPC_Int_send_request(&request, &rx.confirm));
        for (uint8_t byte : rx.guard)
        {
            EXPECT_EQ(GUARD, byte);
        }
    }
}
