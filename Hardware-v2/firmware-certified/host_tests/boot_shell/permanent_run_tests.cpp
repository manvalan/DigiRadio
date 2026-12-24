// uses-cert: stamp-file GOLD 0316-CA08-7D6B-B28A
/// @file
/// Host tests of the permanent run condition of the board: it never stops.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot_shell/permanent_run.hpp"
#include "shell_test_constants.hpp"

/// The board's condition keeps the loop running on every query.
// uses-cert: stamp GOLD 961E-4005-9356-375B
TEST(PermanentRunTest, KeepsRunningOnEveryQuery)
{
    const boot_shell::PermanentRun run;
    for (std::size_t query = 0; query < boot_shell_test::kExtraPeriods;
         ++query) {
        EXPECT_TRUE(run.keepRunning());
    }
}
