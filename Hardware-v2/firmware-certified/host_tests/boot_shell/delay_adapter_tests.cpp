// uses-cert: stamp-file GOLD 5B94-5FFC-74DC-D461
/// @file
/// Host tests of the delay adapter: the boot path waits through the seam.

#include <gtest/gtest.h>

#include "boot_shell/delay_adapter.hpp"
#include "fake_timing_apis.hpp"
#include "shell_test_constants.hpp"

/// The adapter forwards each wait to the delay seam, unchanged.
// uses-cert: stamp GOLD 2112-728D-51D3-7FAE
TEST(DelayAdapterTest, ForwardsEachWaitToTheSeam)
{
    boot_shell_test::FakeEspDelayApi seam;
    boot_shell::DelayAdapter delay(seam);
    delay.wait(boot_shell_test::kSampleDelay);
    delay.wait(boot_shell_test::kSampleDelay);
    ASSERT_EQ(seam.delays().size(), 2U);
    EXPECT_EQ(seam.delays().front(), boot_shell_test::kSampleDelay);
    EXPECT_EQ(seam.delays().back(), boot_shell_test::kSampleDelay);
}

/// A wait of zero is still forwarded: the caller decides, not the adapter.
// uses-cert: stamp GOLD CE3C-2BE5-5A4F-7869
TEST(DelayAdapterTest, ForwardsAZeroWait)
{
    boot_shell_test::FakeEspDelayApi seam;
    boot_shell::DelayAdapter delay(seam);
    delay.wait(core::Delay<core::ms>{0});
    ASSERT_EQ(seam.delays().size(), 1U);
    EXPECT_EQ(seam.delays().front(), core::Delay<core::ms>{0});
}
