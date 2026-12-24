// uses-cert: stamp-file GOLD FC94-C5CE-D46A-5C8C
/// @file
/// Host tests of the boot loop guard that counts abnormal resets in a row.

#include <cstddef>
#include <cstdint>
#include <expected>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/reset_history.hpp"
#include "boot/reset_reason.hpp"
#include "fakes.hpp"
#include "test_constants.hpp"

namespace {

/// Abnormal boots in a row that still continue: one less than the limit.
constexpr std::size_t kBootsBelowLimit = boot::kMaxAbnormalResets - 1;

/// Runs one boot after a reset of the given cause and returns its guard.
// uses-cert: stamp GOLD 623C-6A27-8F67-039B
boot::BootLoopGuard bootAfter(fakes::FakeResetHistory& history,
                              boot::ResetKind kind)
{
    history.setLastReset(kind);
    boot::BootLoopGuard guard(history, boot::kMaxAbnormalResets);
    guard.recordBoot();
    return guard;
}

/// Runs the given number of boots after the same kind of reset.
// uses-cert: stamp GOLD C674-6A61-A241-5C81
void repeatBoots(fakes::FakeResetHistory& history, boot::ResetKind kind,
                 std::size_t times)
{
    for (std::size_t boot = 0; boot < times; ++boot) {
        bootAfter(history, kind);
    }
}

/// Runs a boot that reaches the stability point and confirms itself.
// uses-cert: stamp GOLD 2F8E-BE14-2E88-E58C
void stableBoot(fakes::FakeResetHistory& history)
{
    boot::BootLoopGuard guard(history, boot::kMaxAbnormalResets);
    static_cast<void>(guard.onStable());
}

}  // namespace

/// Fixture with an empty reset history.
// uses-cert: stamp GOLD 9643-23A1-C435-9BD7
class BootLoopGuardTest : public ::testing::Test {
protected:
    fakes::CallLog log_;
    fakes::FakeResetHistory history_{log_};
};

// uses-cert: stamp GOLD 1740-958A-9B05-64EB
TEST_F(BootLoopGuardTest, FirstAbnormalBootContinues)
{
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
}

// uses-cert: stamp GOLD 1342-1B74-1370-24D1
TEST_F(BootLoopGuardTest, BootsBelowTheLimitContinue)
{
    for (std::size_t boot = 0; boot < kBootsBelowLimit; ++boot) {
        EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
                  boot::GuardAction::ContinueBoot);
    }
}

// uses-cert: stamp GOLD ECE6-D6FC-0137-1C66
TEST_F(BootLoopGuardTest, AbnormalBootAtTheLimitGoesToSafe)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::GoToSafe);
}

/// A reset whose cause the history does not name is still a fault: if it
/// were ignored, a boot loop caused by it would never reach the safe image.
// uses-cert: stamp GOLD 7871-3C49-23FD-F849
TEST_F(BootLoopGuardTest, UnknownResetCountsAsAbnormal)
{
    repeatBoots(history_, boot::ResetKind::Other, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Other).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD 7DA4-6F9F-7463-3B1D
TEST_F(BootLoopGuardTest, WatchdogBootAtTheLimitGoesToSafe)
{
    repeatBoots(history_, boot::ResetKind::Watchdog, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Watchdog).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD 23F4-35B8-56B9-06F0
TEST_F(BootLoopGuardTest, SoftwareResetDoesNotCountNorClear)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    repeatBoots(history_, boot::ResetKind::Software, 1);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD 24BD-142E-149D-4052
TEST_F(BootLoopGuardTest, PowerOnResetDoesNotCountNorClear)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    repeatBoots(history_, boot::ResetKind::PowerOn, 1);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD F372-0DDB-FCDE-126E
TEST_F(BootLoopGuardTest, StableBootClearsTheCount)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    stableBoot(history_);
    EXPECT_EQ(history_.abnormalCount().value(), 0);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
}

// uses-cert: stamp GOLD DD12-2054-5433-03E5
TEST_F(BootLoopGuardTest, CounterStartsOverAfterGoingToSafe)
{
    repeatBoots(history_, boot::ResetKind::Panic, boot::kMaxAbnormalResets);
    EXPECT_EQ(history_.abnormalCount().value(), 0);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
}

// uses-cert: stamp GOLD 110F-BCC0-4A55-24E8
TEST_F(BootLoopGuardTest, FailedWriteBelowTheLimitContinuesAndIsReported)
{
    history_.failWrites();
    const boot::BootLoopGuard guard =
        bootAfter(history_, boot::ResetKind::Panic);
    EXPECT_EQ(guard.action(), boot::GuardAction::ContinueBoot);
    ASSERT_FALSE(guard.historyError().has_value());
    EXPECT_EQ(guard.historyError().error(), boot::HistoryError::WriteFailed);
}

// uses-cert: stamp GOLD 31AA-6F7A-EB19-4233
TEST_F(BootLoopGuardTest, FailedWriteAtTheLimitGoesToSafeAndIsReported)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    history_.failWrites();
    const boot::BootLoopGuard guard =
        bootAfter(history_, boot::ResetKind::Panic);
    EXPECT_EQ(guard.action(), boot::GuardAction::GoToSafe);
    ASSERT_FALSE(guard.historyError().has_value());
    EXPECT_EQ(guard.historyError().error(), boot::HistoryError::WriteFailed);
}

// uses-cert: stamp GOLD A54B-304B-2D6C-7FDB
TEST_F(BootLoopGuardTest, SuccessfulWriteIsReportedAsNoError)
{
    const boot::BootLoopGuard guard =
        bootAfter(history_, boot::ResetKind::Panic);
    EXPECT_TRUE(guard.historyError().has_value());
}

/// A clear that the storage refuses is returned to be tried again, and is
/// not a failure of the history of this boot.
// uses-cert: stamp GOLD 5424-3D44-AC0A-2445
TEST_F(BootLoopGuardTest, FailedClearOnStableBootIsReturnedNotKept)
{
    repeatBoots(history_, boot::ResetKind::Panic, 1);
    history_.failWrites();
    boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
    const auto cleared = guard.onStable();
    ASSERT_FALSE(cleared.has_value());
    EXPECT_EQ(cleared.error(), boot::HistoryError::WriteFailed);
    EXPECT_TRUE(guard.historyError().has_value());
    EXPECT_EQ(history_.abnormalCount().value(), 1);
}

/// A counter that cannot be read at the stable uptime is returned as well.
// uses-cert: stamp GOLD F4CB-E97E-4CF3-D474
TEST_F(BootLoopGuardTest, UnreadableCounterOnStableBootIsReturned)
{
    history_.failReads();
    boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
    const auto cleared = guard.onStable();
    ASSERT_FALSE(cleared.has_value());
    EXPECT_EQ(cleared.error(), boot::HistoryError::ReadFailed);
    EXPECT_TRUE(guard.historyError().has_value());
}

/// Three presses of the RESET button in a row never send the device to the
/// safe image: an external reset is a normal reset.
// uses-cert: stamp GOLD 6F0C-35A5-CD1D-8073
TEST_F(BootLoopGuardTest, ThreeResetPressesDoNotGoToSafe)
{
    const boot::ResetKind press =
        boot::mapResetReason(boot::RawResetReason::External);
    repeatBoots(history_, press, boot::kMaxAbnormalResets);
    EXPECT_EQ(history_.abnormalCount().value(), 0);
    EXPECT_EQ(bootAfter(history_, press).action(),
              boot::GuardAction::ContinueBoot);
}

/// A brownout is a power event, not a fault of the image: three in a row,
/// and many more, leave the board on the working firmware.
// uses-cert: stamp GOLD E80D-4E2F-7000-BED8
TEST_F(BootLoopGuardTest, BrownoutsInARowStayInWork)
{
    const boot::ResetKind brownout =
        boot::mapResetReason(boot::RawResetReason::Brownout);
    for (std::size_t boot = 0; boot < boot_test::kManyBoots; ++boot) {
        EXPECT_EQ(bootAfter(history_, brownout).action(),
                  boot::GuardAction::ContinueBoot);
    }
    EXPECT_EQ(history_.abnormalCount().value(), 0);
}

/// Brownouts between panics neither add to the count nor clear it.
// uses-cert: stamp GOLD 4D7F-7D3B-0401-2B3C
TEST_F(BootLoopGuardTest, OnlyPanicsCountInAMixedSequence)
{
    repeatBoots(history_, boot::ResetKind::Panic, 1);
    repeatBoots(history_, boot::ResetKind::Brownout,
                boot::kMaxAbnormalResets);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
    repeatBoots(history_, boot::ResetKind::Brownout, 1);
    EXPECT_EQ(history_.abnormalCount().value(), kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::GoToSafe);
}

/// A read of the counter that fails counts as being at the limit: the boot
/// goes to the safe image, and the failed read is reported, never hidden.
// uses-cert: stamp GOLD A70B-5848-EB4D-EF36
TEST_F(BootLoopGuardTest, FailedReadGoesToSafeAndIsReported)
{
    history_.failReads();
    const boot::BootLoopGuard guard =
        bootAfter(history_, boot::ResetKind::Panic);
    EXPECT_EQ(guard.action(), boot::GuardAction::GoToSafe);
    ASSERT_FALSE(guard.historyError().has_value());
    EXPECT_EQ(guard.historyError().error(), boot::HistoryError::ReadFailed);
}

/// A fresh guard has written nothing in its boot, so nothing is recorded.
// uses-cert: stamp GOLD 8AA7-AF61-4F18-DB54
TEST_F(BootLoopGuardTest, FreshGuardHasRecordedNothing)
{
    boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
    EXPECT_FALSE(guard.bootWasRecorded());
}

/// A counter write that succeeds in this boot is the proof that it recorded.
// uses-cert: stamp GOLD E87A-22AE-850B-DF30
TEST_F(BootLoopGuardTest, SuccessfulWriteRecordsTheBoot)
{
    EXPECT_TRUE(bootAfter(history_, boot::ResetKind::Panic).bootWasRecorded());
}

/// A counter write that fails leaves the boot unrecorded.
// uses-cert: stamp GOLD 35FB-35DB-DF0E-85EA
TEST_F(BootLoopGuardTest, FailedWriteLeavesTheBootUnrecorded)
{
    history_.failWrites();
    EXPECT_FALSE(
        bootAfter(history_, boot::ResetKind::Panic).bootWasRecorded());
}

/// A boot after a normal reset still stores the unchanged counter, so it is
/// recorded. Updated by the Architect's decision that every boot writes the
/// counter; the earlier version expected no write after a normal reset.
// uses-cert: stamp GOLD 9682-C4FE-F118-5E83
TEST_F(BootLoopGuardTest, NormalBootRewritesTheCounterAndIsRecorded)
{
    EXPECT_TRUE(
        bootAfter(history_, boot::ResetKind::Software).bootWasRecorded());
}
