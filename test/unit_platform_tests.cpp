// Tests of the platform functions: no device needed
#include <gtest/gtest.h>

extern "C" {
#include "platform.h"
}

TEST(PlatformTest, delayWaitsForTheRequestedDuration)
{
    const unsigned long long start = Platform_get_timestamp_ms_monotonic();
    Platform_delay_ms(100);
    const unsigned long long duration = Platform_get_timestamp_ms_monotonic() - start;

    // 1 ms less: the timestamps are rounded down. No strict maximum, the
    // computer can be busy
    EXPECT_GE(duration, 99u);
    EXPECT_LT(duration, 2000u);
}
