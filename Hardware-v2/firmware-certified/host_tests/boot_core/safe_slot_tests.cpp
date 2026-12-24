// uses-cert: stamp-file GOLD 8576-B363-04C7-9F3D
/// @file
/// Host tests of the safe-slot helpers shared by the boot endpoints.

#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "boot/boot_error.hpp"
#include "boot/safe_slot.hpp"
#include "boot/slot_info.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"

namespace {

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot.
constexpr std::uint8_t kSecondSlot = 1;

}  // namespace

/// Fixture of a flash whose two slots the test sets up.
// uses-cert: stamp GOLD F5B2-E110-DBD0-E7B5
class SafeSlotTest : public ::testing::Test {
protected:
    fakes::CallLog log_;
    fakes::FakeSlotTable slots_{log_};
    fakes::FakeBootControl control_{log_};
};

/// Without a safe image on the flash no slot is found, and that is not an
/// error.
// uses-cert: stamp GOLD 6AC5-F4B4-B0F5-1838
TEST_F(SafeSlotTest, NoSafeImageFindsNothing)
{
    slots_.setContent(kFirstSlot, boot::SlotContent::Production);
    const auto found = boot::findRestorableSafeSlot(slots_);
    ASSERT_TRUE(found.has_value());
    EXPECT_FALSE(found->has_value());
}

/// An idle safe image is found by its index.
// uses-cert: stamp GOLD 3B2A-09D7-E1F4-9CC2
TEST_F(SafeSlotTest, IdleSafeImageIsFound)
{
    slots_.setRunning(kFirstSlot);
    slots_.setContent(kSecondSlot, boot::SlotContent::Safe);
    const auto found = boot::findRestorableSafeSlot(slots_);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(*found, std::optional<core::SlotIndex>(
                          core::SlotIndex::fixed(
                              boot::SlotNumber{kSecondSlot})));
}

/// The safe image that is running is not a slot to boot into.
// uses-cert: stamp GOLD 8389-56E1-69DE-847C
TEST_F(SafeSlotTest, RunningSafeImageFindsNothing)
{
    slots_.setRunning(kSecondSlot);
    slots_.setContent(kSecondSlot, boot::SlotContent::Safe);
    const auto found = boot::findRestorableSafeSlot(slots_);
    ASSERT_TRUE(found.has_value());
    EXPECT_FALSE(found->has_value());
}

/// A slot that cannot be read is reported, not taken for an empty flash.
// uses-cert: stamp GOLD 90EE-36F9-E679-35D7
TEST_F(SafeSlotTest, UnreadableSlotIsReported)
{
    slots_.failRead(kFirstSlot);
    const auto found = boot::findRestorableSafeSlot(slots_);
    ASSERT_FALSE(found.has_value());
    EXPECT_EQ(found.error(), boot::BootError::SlotReadFailed);
}

/// Booting into a slot selects it, then restarts the board.
// uses-cert: stamp GOLD ECDE-680C-E08F-0A29
TEST_F(SafeSlotTest, BootIntoSlotSelectsThenRestarts)
{
    const auto booted = boot::bootIntoSlot(
        control_,
        core::SlotIndex::fixed(boot::SlotNumber{kSecondSlot}));
    EXPECT_TRUE(booted.has_value());
    EXPECT_EQ(log_.calls().size(), 2U);
    EXPECT_EQ(log_.calls()[0], "control.selectSlot.1");
    EXPECT_EQ(log_.calls()[1], "control.restart");
}

/// A slot that cannot be selected is not booted: no restart follows.
// uses-cert: stamp GOLD EF4D-A075-430B-2C07
TEST_F(SafeSlotTest, FailedSelectionDoesNotRestart)
{
    control_.failSelect();
    const auto booted = boot::bootIntoSlot(
        control_,
        core::SlotIndex::fixed(boot::SlotNumber{kSecondSlot}));
    ASSERT_FALSE(booted.has_value());
    EXPECT_EQ(booted.error(), boot::BootError::ActivationFailed);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}
