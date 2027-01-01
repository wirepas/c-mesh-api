// Tests of the maximum duration without answer, with a node which never answers:
// no device needed
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

#include <gtest/gtest.h>

extern "C" {
#include "serial.h"
#include "wpc_internal.h"

// Used instead of the serial driver of the platform library
int Serial_open(const char*, unsigned long)
{
    return 0;
}

int Serial_close(void)
{
    return 0;
}

int Serial_read(unsigned char*, unsigned int timeout_ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(timeout_ms));
    return 0;
}

int Serial_write(const unsigned char*, unsigned int buffer_size)
{
    return buffer_size;
}
}

namespace
{
constexpr int STILL_RUNNING = 42;

void wait_and_exit()
{
    // More than the duration of 1 s set by the tests, less than the default one
    std::this_thread::sleep_for(std::chrono::seconds(4));
    _Exit(STILL_RUNNING);
}

void open_set_1s_and_close()
{
    WPC_Int_initialize("", 0);
    WPC_Int_set_timeout_s_no_answer(1);
    // A close before the start of the polling thread would not stop it. The
    // first poll is only done after 500 ms
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    WPC_Int_close();
    // Checked by the tests, to be sure that the process did not end before
    fputs("closed\n", stderr);
}

class NoAnswerDeathTest : public testing::Test
{
protected:
    void SetUp() override
    {
        // The library creates threads and ends the process
        testing::GTEST_FLAG(death_test_style) = "threadsafe";
    }
};
} // namespace

TEST_F(NoAnswerDeathTest, defaultDurationIsLongerThanTheTest)
{
    EXPECT_EXIT({
        WPC_Int_initialize("", 0);
        wait_and_exit();
    }, testing::ExitedWithCode(STILL_RUNNING), "");
}

TEST_F(NoAnswerDeathTest, durationSetBeforeInitIsUsed)
{
    EXPECT_EXIT({
        WPC_Int_set_timeout_s_no_answer(1);
        WPC_Int_initialize("", 0);
        wait_and_exit();
    }, testing::ExitedWithCode(EXIT_FAILURE), "");
}

TEST_F(NoAnswerDeathTest, durationIsKeptAfterClose)
{
    EXPECT_EXIT({
        open_set_1s_and_close();
        WPC_Int_initialize("", 0);
        wait_and_exit();
    }, testing::ExitedWithCode(EXIT_FAILURE), "closed");
}

TEST_F(NoAnswerDeathTest, durationIsNotCheckedAfterClose)
{
    EXPECT_EXIT({
        open_set_1s_and_close();
        std::this_thread::sleep_for(std::chrono::seconds(2));

        wpc_frame_t request;
        wpc_frame_t confirm;
        request.primitive_id = MSAP_INDICATION_POLL_REQUEST;
        request.payload_length = 0;
        WPC_Int_send_request(&request, &confirm);
        _Exit(STILL_RUNNING);
    }, testing::ExitedWithCode(STILL_RUNNING), "closed");
}
