// uses-cert: stamp-file GOLD 2BF1-8B91-4EA2-C43C
/// @file
/// Host tests of the slot the installer may write.

#include <optional>

#include <gtest/gtest.h>

#include "boot/ota_target_selector.hpp"
#include "recovery/recovery_target.hpp"
#include "recovery_test_constants.hpp"

namespace {

using boot::RunningState;
using boot::SlotContent;
using boot::SlotInfo;
using recovery::InstallRefusal;
using recovery::RecoveryTarget;

/// The first slot, with this content and state.
// uses-cert: stamp GOLD 0014-811C-6DD0-9E70
SlotInfo first(SlotContent content, RunningState state)
{
    return SlotInfo::create(boot::SlotNumber{0}, content, state).value();
}

/// The second slot, with this content and state.
// uses-cert: stamp GOLD 116A-3089-9297-7630
SlotInfo second(SlotContent content, RunningState state)
{
    return SlotInfo::create(boot::SlotNumber{1}, content, state).value();
}

/// The running production in the first slot.
// uses-cert: stamp GOLD FBDE-A0D0-C26F-B459
SlotInfo runningFirst()
{
    return first(SlotContent::Production, RunningState::Running);
}

// uses-cert: stamp GOLD 1698-023B-56D2-1BBA
TEST(RecoveryTarget, WritesTheOtherSlotThatHoldsARecovery)
{
    const auto target = RecoveryTarget::select(
        runningFirst(),
        second(SlotContent::Safe, RunningState::NotRunning));

    ASSERT_TRUE(target.has_value());
    EXPECT_EQ(target->index().value().value(), 1);
}

// uses-cert: stamp GOLD D571-5FDD-6BDE-E638
TEST(RecoveryTarget, WritesTheOtherSlotThatIsEmpty)
{
    const auto target = RecoveryTarget::select(
        first(SlotContent::Empty, RunningState::NotRunning),
        second(SlotContent::Production, RunningState::Running));

    ASSERT_TRUE(target.has_value());
    EXPECT_EQ(target->index().value().value(), 0);
}

// uses-cert: stamp GOLD 2F6F-CFF8-C5A1-1AB0
TEST(RecoveryTarget, NeverWritesAProductionImage)
{
    const auto target = RecoveryTarget::select(
        runningFirst(),
        second(SlotContent::Production, RunningState::NotRunning));

    ASSERT_FALSE(target.has_value());
    EXPECT_EQ(target.error(), InstallRefusal::TargetProduction);
}

// uses-cert: stamp GOLD A797-42BD-97C5-6759
TEST(RecoveryTarget, RefusesWhenNeitherSlotIsRunning)
{
    const auto target = RecoveryTarget::select(
        first(SlotContent::Safe, RunningState::NotRunning),
        second(SlotContent::Empty, RunningState::NotRunning));

    ASSERT_FALSE(target.has_value());
    EXPECT_EQ(target.error(), InstallRefusal::TargetRunning);
}

// uses-cert: stamp GOLD B630-9FD7-D684-CA9C
TEST(RecoveryTarget, RefusesWhenBothSlotsAreRunning)
{
    const auto target = RecoveryTarget::select(
        runningFirst(), second(SlotContent::Safe, RunningState::Running));

    ASSERT_FALSE(target.has_value());
    EXPECT_EQ(target.error(), InstallRefusal::TargetRunning);
}

/// The upload path keeps its guard: it never writes the recovery slot.
// uses-cert: stamp GOLD 45FE-511B-B6F7-9369
TEST(RecoveryTarget, LeavesTheUploadGuardAsItWas)
{
    const auto upload = boot::OtaTargetSelector::select(
        runningFirst(),
        second(SlotContent::Safe, RunningState::NotRunning));

    ASSERT_FALSE(upload.has_value());
    EXPECT_EQ(upload.error(), boot::RefusalReason::NoWritableSlot);
}

}  // namespace
