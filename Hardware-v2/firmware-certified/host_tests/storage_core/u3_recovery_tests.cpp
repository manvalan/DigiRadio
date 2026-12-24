// uses-cert: stamp-file GOLD EFC3-0433-5C48-45F7
/// @file
/// Host tests of the recovery of U3, pin by pin and frame by frame.

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_u3_bit_bang.hpp"
#include "storage/u3_recovery.hpp"

namespace {

using core::PinLevel;
using storage_test::FakeU3BitBang;
using Events = std::vector<std::string>;

/// The sequence of the safe firmware: DO sample, FF FF with DO high, 66,
/// 99, AB.
const Events kSafeSequence{
    "claim",  "wait 50",   "pull down", "wait 200", "read",    "pull up",
    "wait 200", "read",    "pull none", "drive 1",  "cs 0",    "out ff",
    "out ff", "cs 1",      "release",   "wait 10",  "cs 0",    "out 66",
    "cs 1",   "wait 10",   "cs 0",      "out 99",   "cs 1",    "wait 100",
    "cs 0",   "out ab",    "cs 1",      "wait 50"};

// uses-cert: stamp GOLD 21D8-5C23-B2C2-77E8
TEST(U3Recovery, RunsTheSequenceOfTheSafeFirmware)
{
    FakeU3BitBang pins;
    EXPECT_TRUE(storage::recoverU3(pins));
    EXPECT_EQ(pins.events, kSafeSequence);
}

// uses-cert: stamp GOLD C90D-A8F7-4C29-0F89
TEST(U3Recovery, DrivesDoHighOnlyAroundTheFfFfFrame)
{
    FakeU3BitBang pins;
    static_cast<void>(storage::recoverU3(pins));
    const auto drive = std::ranges::find(pins.events, "drive 1");
    const auto release = std::ranges::find(pins.events, "release");
    ASSERT_TRUE(drive < release);
    EXPECT_EQ(Events(drive + 1, release),
              (Events{"cs 0", "out ff", "out ff", "cs 1"}));
    EXPECT_EQ(std::ranges::count(pins.events, "drive 1"), 1);
}

// uses-cert: stamp GOLD 9BE9-E342-F4FF-2DC0
TEST(U3Recovery, ReportsDoWithEachPull)
{
    FakeU3BitBang pins;
    pins.down = PinLevel::High;
    pins.up = PinLevel::Low;
    const auto idle = storage::recoverU3(pins);
    ASSERT_TRUE(idle);
    EXPECT_EQ(idle->pulledDown, PinLevel::High);
    EXPECT_EQ(idle->pulledUp, PinLevel::Low);
}

// uses-cert: stamp GOLD C56E-10E1-E00E-0140
TEST(U3Recovery, PadsThatCannotBeClaimedSendNothing)
{
    FakeU3BitBang pins;
    pins.claimResult = std::unexpected{platform::PlatformError::Driver};
    EXPECT_FALSE(storage::recoverU3(pins));
    EXPECT_EQ(pins.events, Events{"claim"});
}

}  // namespace
