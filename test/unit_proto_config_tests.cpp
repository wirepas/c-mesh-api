// Tests of the proto API configuration requests: no device needed
#include <cstring>
#include <memory>

#include <gtest/gtest.h>

extern "C" {
#include "common.h"
#include "pb_encode.h"
#include "proto_config.h"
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
