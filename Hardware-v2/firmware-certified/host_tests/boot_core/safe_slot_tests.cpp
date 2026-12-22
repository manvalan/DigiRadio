// uses-cert: stamp-file GOLD 1411-66F4-68C4-3ACC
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
// uses-cert: stamp GOLD 3161-4209-636D-93B1
class SafeSlotTest : public ::testing::Test {
protected:
    fakes::CallLog log_;
    fakes::FakeSlotTable slots_{log_};
    fakes::FakeBootControl control_{log_};
};

/// Without a safe image on the flash no slot is found, and that is not an
/// error.
// uses-cert: stamp GOLD 6F6D-0CD9-F224-236F
TEST_F(SafeSlotTest, NoSafeImageFindsNothing)
{
    slots_.setContent(kFirstSlot, boot::SlotContent::Production);
    const auto found = boot::findRestorableSafeSlot(slots_);
    ASSERT_TRUE(found.has_value());
    EXPECT_FALSE(found->has_value());
}

/// An idle safe image is found by its index.
// uses-cert: stamp GOLD 75D4-0480-1DEE-A421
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
// uses-cert: stamp GOLD 5970-4F7E-C994-26B7
TEST_F(SafeSlotTest, RunningSafeImageFindsNothing)
{
    slots_.setRunning(kSecondSlot);
    slots_.setContent(kSecondSlot, boot::SlotContent::Safe);
    const auto found = boot::findRestorableSafeSlot(slots_);
    ASSERT_TRUE(found.has_value());
    EXPECT_FALSE(found->has_value());
}

/// A slot that cannot be read is reported, not taken for an empty flash.
// uses-cert: stamp GOLD 823B-E8DC-A3B7-D861
TEST_F(SafeSlotTest, UnreadableSlotIsReported)
{
    slots_.failRead(kFirstSlot);
    const auto found = boot::findRestorableSafeSlot(slots_);
    ASSERT_FALSE(found.has_value());
    EXPECT_EQ(found.error(), boot::BootError::SlotReadFailed);
}

/// Booting into a slot selects it, then restarts the board.
// uses-cert: stamp GOLD D161-FBC9-A089-BC20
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
// uses-cert: stamp GOLD A81C-77A5-74D6-3798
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
