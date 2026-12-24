// uses-cert: stamp-file GOLD D410-0DCE-AB32-59AE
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

// uses-cert: stamp GOLD 78F1-8A39-CFDE-A499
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

// uses-cert: stamp GOLD 2D41-5AAD-BD1D-7FEE
TEST(SlotInfo, IndexOutsideTheSlotsIsRefused)
{
    const auto made = boot::SlotInfo::create(
        boot::SlotNumber{kMissingSlot}, boot::SlotContent::Empty,
        boot::RunningState::NotRunning);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::SlotError::IndexOutOfRange);
}

// uses-cert: stamp GOLD BF32-AD45-1903-FA9D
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

// uses-cert: stamp GOLD B789-F377-6583-AEDF
TEST(SlotInfo, SlotNotRunningReportsSo)
{
    const auto made = boot::SlotInfo::create(boot::SlotNumber{kFirstSlot},
                                             boot::SlotContent::Empty,
                                             boot::RunningState::NotRunning);
    ASSERT_TRUE(made.has_value());
    EXPECT_FALSE(made->isRunning());
}
