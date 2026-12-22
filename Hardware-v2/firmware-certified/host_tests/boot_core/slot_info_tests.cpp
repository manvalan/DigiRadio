// uses-cert: stamp-file GOLD 860A-39D3-2FCF-1568
/// @file
/// Host tests of the description of one OTA slot.

#include <cstdint>
#include <expected>

#include <gtest/gtest.h>

#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"

namespace {

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot.
constexpr std::uint8_t kSecondSlot = 1;

/// Index of the slot that does not exist on the flash.
constexpr std::uint8_t kMissingSlot = boot::kOtaSlotCount;

}  // namespace

// uses-cert: stamp GOLD E1E2-A68D-D514-B907
TEST(SlotInfo, FirstAndLastExistingSlotAreAccepted)
{
    EXPECT_TRUE(boot::SlotInfo::create(boot::SlotNumber{kFirstSlot},
                                       boot::SlotContent::Empty,
                                       boot::RunningState::NotRunning)
                    .has_value());
    EXPECT_TRUE(boot::SlotInfo::create(boot::SlotNumber{kSecondSlot},
                                       boot::SlotContent::Safe,
                                       boot::RunningState::Running)
                    .has_value());
}

// uses-cert: stamp GOLD 0F8A-D1E4-FA9B-41B5
TEST(SlotInfo, IndexOutsideTheSlotsIsRefused)
{
    const auto made = boot::SlotInfo::create(
        boot::SlotNumber{kMissingSlot}, boot::SlotContent::Empty,
        boot::RunningState::NotRunning);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::SlotError::IndexOutOfRange);
}

// uses-cert: stamp GOLD 9555-6445-D13C-AFE1
TEST(SlotInfo, KeepsIndexContentAndRunningState)
{
    const auto made = boot::SlotInfo::create(boot::SlotNumber{kSecondSlot},
                                             boot::SlotContent::Production,
                                             boot::RunningState::Running);
    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->index().value(), boot::SlotNumber{kSecondSlot});
    EXPECT_EQ(made->content(), boot::SlotContent::Production);
    EXPECT_TRUE(made->isRunning());
}

// uses-cert: stamp GOLD F01B-BB6D-FD1B-7EED
TEST(SlotInfo, SlotNotRunningReportsSo)
{
    const auto made = boot::SlotInfo::create(boot::SlotNumber{kFirstSlot},
                                             boot::SlotContent::Empty,
                                             boot::RunningState::NotRunning);
    ASSERT_TRUE(made.has_value());
    EXPECT_FALSE(made->isRunning());
}
