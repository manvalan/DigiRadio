// uses-cert: stamp-file GOLD B1F8-FDF4-1A95-CF6A
/// @file
/// Host tests of the permanent run condition of the board: it never stops.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot_shell/permanent_run.hpp"
#include "shell_test_constants.hpp"

/// The board's condition keeps the loop running on every query.
// uses-cert: stamp GOLD DC05-FF4A-C491-B030
TEST(PermanentRunTest, KeepsRunningOnEveryQuery)
{
    const boot_shell::PermanentRun run;
    for (std::size_t query = 0; query < boot_shell_test::kExtraPeriods;
         ++query) {
        EXPECT_TRUE(run.keepRunning());
    }
}
