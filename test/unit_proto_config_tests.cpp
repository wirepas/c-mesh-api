// Tests of the proto API configuration requests: no device needed
#include <cstring>
#include <malloc.h>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

extern "C" {
#include "common.h"
#include "pb_encode.h"
#include "proto_config.h"
#include "wpc_proto.h"
}

TEST(ProtoConfigTest, setConfigForAnotherSinkGivesAnEmptyConfig)
{
    ASSERT_TRUE(Common_init("gateway", "model", "version", "sink0"));

    auto req = std::make_unique<wp_SetConfigReq>();
    req->header.req_id = 42;
    strcpy(req->config.sink_id, "sink1");

    // Response is allocated with malloc: its content is undefined
    auto resp = std::make_unique<wp_SetConfigResp>();
    memset((void*) resp.get(), 0xA5, sizeof(*resp));

    ASSERT_EQ(APP_RES_PROTO_OK, Proto_config_handle_set_config(req.get(), resp.get()));
    EXPECT_EQ(42u, resp->header.req_id);
    EXPECT_EQ(wp_ErrorCode_INVALID_SINK_ID, resp->header.res);

    const wp_SinkReadConfig empty = wp_SinkReadConfig_init_zero;
    size_t empty_size = 0;
    size_t config_size = 0;
    ASSERT_TRUE(pb_get_encoded_size(&empty_size, wp_SinkReadConfig_fields, &empty));
    ASSERT_TRUE(pb_get_encoded_size(&config_size, wp_SinkReadConfig_fields, &resp->config));
    EXPECT_EQ(empty_size, config_size);
}

TEST(ProtoConfigTest, gatewayInfoCanBeEncodedFromUndefinedMemory)
{
    ASSERT_TRUE(Common_init("gateway", "model", "version", "sink0"));

    auto req = std::make_unique<wp_GetGwInfoReq>();
    req->header.req_id = 42;

    // Response is allocated with malloc: its content is undefined
    auto resp = std::make_unique<wp_GetGwInfoResp>();
    memset((void*) resp.get(), 0xA5, sizeof(*resp));

    ASSERT_EQ(APP_RES_PROTO_OK,
              Proto_config_handle_get_gateway_info_request(req.get(), resp.get()));
    EXPECT_EQ(0u, resp->info.gw_features_count);

    size_t size = 0;
    EXPECT_TRUE(pb_get_encoded_size(&size, wp_GetGwInfoResp_fields, resp.get()));
}

TEST(ProtoConfigTest, requestsAreFreed)
{
    ASSERT_TRUE(Common_init("gateway", "model", "version", "sink0"));

    wp_GetGwInfoReq info_req = wp_GetGwInfoReq_init_zero;
    info_req.header.req_id = 42;
    wp_WirepasMessage wirepas = wp_WirepasMessage_init_zero;
    wirepas.get_gateway_info_req = &info_req;
    wp_GenericMessage message = wp_GenericMessage_init_zero;
    message.wirepas = &wirepas;

    std::vector<uint8_t> request(WPC_PROTO_MAX_RESPONSE_SIZE);
    pb_ostream_t stream = pb_ostream_from_buffer(request.data(), request.size());
    ASSERT_TRUE(pb_encode(&stream, wp_GenericMessage_fields, &message));

    std::vector<uint8_t> response(WPC_PROTO_MAX_RESPONSE_SIZE);
    auto handle_request = [&] {
        size_t size = response.size();
        ASSERT_EQ(APP_RES_PROTO_OK,
                  WPC_Proto_handle_request(request.data(), stream.bytes_written,
                                           response.data(), &size));
    };

    // The first one can do allocations which are kept (logs)
    handle_request();
    const size_t used = mallinfo2().uordblks;
    for (int i = 0; i < 100; i++)
    {
        handle_request();
    }
    // Small margin for the C library: at least 100 bytes per request without the release
    EXPECT_LT(mallinfo2().uordblks, used + 1000);
}
