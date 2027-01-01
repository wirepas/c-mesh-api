// Tests of the received data indications: no device needed
#include <cstring>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

extern "C" {
#include "dsap.h"
}

namespace
{
int received_count;
std::vector<uint8_t> received_data;

bool on_data_received(const uint8_t* bytes, size_t num_bytes, app_addr_t, app_addr_t,
                      app_qos_e, uint8_t, uint8_t, uint32_t, uint8_t, unsigned long long)
{
    received_count++;
    received_data.assign(bytes, bytes + num_bytes);
    return true;
}

class DsapTest : public testing::Test
{
protected:
    void SetUp() override
    {
        dsap_init();
        received_count = 0;
        received_data.clear();
#ifdef REGISTER_DATA_PER_ENDPOINT
        ASSERT_TRUE(dsap_register_for_data(0, on_data_received));
#else
        ASSERT_TRUE(dsap_register_for_data(on_data_received));
#endif
    }

    // On the heap, to detect a read after the end with AddressSanitizer
    template <typename T>
    static std::unique_ptr<T> make_indication(uint8_t apdu_length)
    {
        auto ind = std::make_unique<T>();
        ind->src_add = 1234;
        ind->apdu_length = apdu_length;
        memset(ind->apdu, 0x11, sizeof(ind->apdu));
        return ind;
    }

    static void receive_single_fragment(uint16_t packet_id, uint8_t apdu_length)
    {
        auto ind = make_indication<dsap_data_rx_frag_ind_pl_t>(apdu_length);
        ind->full_packet_id = packet_id;
        ind->fragment_offset_flag = DSAP_FRAG_LAST_FLAG_MASK; // Offset 0, last one
        dsap_data_rx_frag_indication_handler(ind.get(), 0);
    }

    static void receive_data(uint8_t apdu_length)
    {
        auto ind = make_indication<dsap_data_rx_ind_pl_t>(apdu_length);
        dsap_data_rx_indication_handler(ind.get(), 0);
    }
};
} // namespace

TEST_F(DsapTest, fragmentWithMaxLengthIsReceived)
{
    receive_single_fragment(1, MAX_APDU_DSAP_SIZE);
    EXPECT_EQ(1, received_count);
    EXPECT_EQ(std::vector<uint8_t>(MAX_APDU_DSAP_SIZE, 0x11), received_data);
}

TEST_F(DsapTest, fragmentWithWrongLengthIsDropped)
{
    receive_single_fragment(2, MAX_APDU_DSAP_SIZE + 1);
    receive_single_fragment(3, UINT8_MAX);
    EXPECT_EQ(0, received_count);

    // Nothing is kept from the dropped fragment: same id is still usable
    receive_single_fragment(3, 10);
    EXPECT_EQ(1, received_count);
    EXPECT_EQ(std::vector<uint8_t>(10, 0x11), received_data);
}

TEST_F(DsapTest, dataWithMaxLengthIsReceived)
{
    receive_data(MAX_APDU_DSAP_SIZE);
    EXPECT_EQ(1, received_count);
    EXPECT_EQ(std::vector<uint8_t>(MAX_APDU_DSAP_SIZE, 0x11), received_data);
}

TEST_F(DsapTest, dataWithWrongLengthIsDropped)
{
    receive_data(MAX_APDU_DSAP_SIZE + 1);
    receive_data(UINT8_MAX);
    EXPECT_EQ(0, received_count);
}
