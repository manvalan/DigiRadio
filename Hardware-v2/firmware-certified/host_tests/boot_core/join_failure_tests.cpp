// uses-cert: stamp-file GOLD A96F-B0EF-2FBD-3755
/// @file
/// Host tests of the reasons of a failed join.

#include <gtest/gtest.h>

#include "boot/join_failure.hpp"
#include "test_constants.hpp"

namespace {

using boot::JoinFailureCause;

}  // namespace

/// The handshake and authentication reasons are refused passwords.
// uses-cert: stamp GOLD 2B70-8799-88F9-6A95
TEST(JoinFailureCauses, AuthenticationReasons)
{
    for (const auto reason : boot_test::kRefusedReasons) {
        EXPECT_EQ(boot::causeOf(reason), JoinFailureCause::Authentication)
            << static_cast<int>(reason);
    }
}

/// A network not found is its own kind; a lost beacon is neither.
// uses-cert: stamp GOLD 5CCA-098D-4756-D3C1
TEST(JoinFailureCauses, OtherReasons)
{
    EXPECT_EQ(boot::causeOf(boot_test::kNotFoundReason),
              JoinFailureCause::NoNetwork);
    EXPECT_EQ(boot::causeOf(boot_test::kBeaconLostReason),
              JoinFailureCause::Other);
}

/// The latch starts empty and forgets on clear.
// uses-cert: stamp GOLD 49AF-020B-932C-43B6
TEST(JoinFailureLatch, KeepsUntilCleared)
{
    boot::JoinFailureLatch latch;
    EXPECT_EQ(latch.cause(), JoinFailureCause::None);
    latch.note(boot_test::kBeaconLostReason);
    EXPECT_EQ(latch.cause(), JoinFailureCause::Other);
    latch.clear();
    EXPECT_EQ(latch.cause(), JoinFailureCause::None);
}

/// A later end of the link does not hide a refused password.
// uses-cert: stamp GOLD F523-B8AE-26D8-D7FC
TEST(JoinFailureLatch, ARefusalIsNotOverwritten)
{
    boot::JoinFailureLatch latch;
    latch.note(boot_test::kRefusedReasons.front());
    latch.note(boot_test::kBeaconLostReason);
    EXPECT_EQ(latch.cause(), JoinFailureCause::Authentication);
}
