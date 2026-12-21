// uses-cert: stamp-file GOLD 5078-D6F7-CE37-E3FE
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

// uses-cert: stamp GOLD 4F72-1412-7118-A14A
TEST(SlotInfo, FirstAndLastExistingSlotAreAccepted)
{
    EXPECT_TRUE(boot::SlotInfo::create(kFirstSlot,
                                       boot::SlotContent::Empty,
                                       boot::RunningState::NotRunning)
                    .has_value());
    EXPECT_TRUE(boot::SlotInfo::create(kSecondSlot,
                                       boot::SlotContent::Safe,
                                       boot::RunningState::Running)
                    .has_value());
}

// uses-cert: stamp GOLD BBD6-F3FC-C7EF-26DB
TEST(SlotInfo, IndexOutsideTheSlotsIsRefused)
{
    const auto made = boot::SlotInfo::create(
        kMissingSlot, boot::SlotContent::Empty, boot::RunningState::NotRunning);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::SlotError::IndexOutOfRange);
}

// uses-cert: stamp GOLD B00B-4A8B-B913-40F2
TEST(SlotInfo, KeepsIndexContentAndRunningState)
{
    const auto made = boot::SlotInfo::create(kSecondSlot,
                                             boot::SlotContent::Production,
                                             boot::RunningState::Running);
    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->index(), kSecondSlot);
    EXPECT_EQ(made->content(), boot::SlotContent::Production);
    EXPECT_TRUE(made->isRunning());
}

// uses-cert: stamp GOLD 2EC1-3CC6-2491-33A1
TEST(SlotInfo, SlotNotRunningReportsSo)
{
    const auto made = boot::SlotInfo::create(kFirstSlot,
                                             boot::SlotContent::Empty,
                                             boot::RunningState::NotRunning);
    ASSERT_TRUE(made.has_value());
    EXPECT_FALSE(made->isRunning());
}
