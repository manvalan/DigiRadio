// uses-cert: stamp-file GOLD 3563-5514-C136-798F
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
// uses-cert: stamp GOLD 2566-8841-4527-21E2
SlotInfo first(SlotContent content, RunningState state)
{
    return SlotInfo::create(boot::SlotNumber{0}, content, state).value();
}

/// The second slot, with this content and state.
// uses-cert: stamp GOLD 4AF7-AEAF-F1A1-3F09
SlotInfo second(SlotContent content, RunningState state)
{
    return SlotInfo::create(boot::SlotNumber{1}, content, state).value();
}

/// The running production in the first slot.
// uses-cert: stamp GOLD BDFA-5298-34F7-F27D
SlotInfo runningFirst()
{
    return first(SlotContent::Production, RunningState::Running);
}

// uses-cert: stamp GOLD 292E-A9A9-1614-3B55
TEST(RecoveryTarget, WritesTheOtherSlotThatHoldsARecovery)
{
    const auto target = RecoveryTarget::select(
        runningFirst(),
        second(SlotContent::Safe, RunningState::NotRunning));

    ASSERT_TRUE(target.has_value());
    EXPECT_EQ(target->index().value().value(), 1);
}

// uses-cert: stamp GOLD E517-3A19-16E5-87E2
TEST(RecoveryTarget, WritesTheOtherSlotThatIsEmpty)
{
    const auto target = RecoveryTarget::select(
        first(SlotContent::Empty, RunningState::NotRunning),
        second(SlotContent::Production, RunningState::Running));

    ASSERT_TRUE(target.has_value());
    EXPECT_EQ(target->index().value().value(), 0);
}

// uses-cert: stamp GOLD 33D9-48F7-C84C-4AFE
TEST(RecoveryTarget, NeverWritesAProductionImage)
{
    const auto target = RecoveryTarget::select(
        runningFirst(),
        second(SlotContent::Production, RunningState::NotRunning));

    ASSERT_FALSE(target.has_value());
    EXPECT_EQ(target.error(), InstallRefusal::TargetProduction);
}

// uses-cert: stamp GOLD 25D4-19A9-91A5-D987
TEST(RecoveryTarget, RefusesWhenNeitherSlotIsRunning)
{
    const auto target = RecoveryTarget::select(
        first(SlotContent::Safe, RunningState::NotRunning),
        second(SlotContent::Empty, RunningState::NotRunning));

    ASSERT_FALSE(target.has_value());
    EXPECT_EQ(target.error(), InstallRefusal::TargetRunning);
}

// uses-cert: stamp GOLD 347F-43D0-1984-95D1
TEST(RecoveryTarget, RefusesWhenBothSlotsAreRunning)
{
    const auto target = RecoveryTarget::select(
        runningFirst(), second(SlotContent::Safe, RunningState::Running));

    ASSERT_FALSE(target.has_value());
    EXPECT_EQ(target.error(), InstallRefusal::TargetRunning);
}

/// The upload path keeps its guard: it never writes the recovery slot.
// uses-cert: stamp GOLD 651C-8E9F-987F-2D9C
TEST(RecoveryTarget, LeavesTheUploadGuardAsItWas)
{
    const auto upload = boot::OtaTargetSelector::select(
        runningFirst(),
        second(SlotContent::Safe, RunningState::NotRunning));

    ASSERT_FALSE(upload.has_value());
    EXPECT_EQ(upload.error(), boot::RefusalReason::NoWritableSlot);
}

}  // namespace
