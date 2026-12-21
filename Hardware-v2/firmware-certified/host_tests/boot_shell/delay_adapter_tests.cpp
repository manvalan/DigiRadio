// uses-cert: stamp-file GOLD F450-E5AC-EEE0-B01E
/// @file
/// Host tests of the delay adapter: the boot path waits through the seam.

#include <gtest/gtest.h>

#include "boot_shell/delay_adapter.hpp"
#include "fake_timing_apis.hpp"
#include "shell_test_constants.hpp"

/// The adapter forwards each wait to the delay seam, unchanged.
// uses-cert: stamp GOLD CAFB-FFEA-C620-0586
TEST(DelayAdapterTest, ForwardsEachWaitToTheSeam)
{
    boot_shell_test::FakeEspDelayApi seam;
    boot_shell::DelayAdapter delay(seam);
    delay.waitMs(boot_shell_test::kSampleDelayMs);
    delay.waitMs(boot_shell_test::kSampleDelayMs);
    ASSERT_EQ(seam.delays().size(), 2U);
    EXPECT_EQ(seam.delays().front(), boot_shell_test::kSampleDelayMs);
    EXPECT_EQ(seam.delays().back(), boot_shell_test::kSampleDelayMs);
}

/// A wait of zero is still forwarded: the caller decides, not the adapter.
// uses-cert: stamp GOLD 0352-76AA-38E6-9F79
TEST(DelayAdapterTest, ForwardsAZeroWait)
{
    boot_shell_test::FakeEspDelayApi seam;
    boot_shell::DelayAdapter delay(seam);
    delay.waitMs(0);
    ASSERT_EQ(seam.delays().size(), 1U);
    EXPECT_EQ(seam.delays().front(), 0U);
}
