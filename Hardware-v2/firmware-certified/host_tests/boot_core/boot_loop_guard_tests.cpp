// uses-cert: stamp-file GOLD FFAA-53BE-244F-BD52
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
// uses-cert: stamp GOLD 07CB-F539-4AEF-54FB
boot::BootLoopGuard bootAfter(fakes::FakeResetHistory& history,
                              boot::ResetKind kind)
{
    history.setLastReset(kind);
    boot::BootLoopGuard guard(history, boot::kMaxAbnormalResets);
    guard.recordBoot();
    return guard;
}

/// Runs the given number of boots after the same kind of reset.
// uses-cert: stamp GOLD 4FAD-CB38-0376-DC00
void repeatBoots(fakes::FakeResetHistory& history, boot::ResetKind kind,
                 std::size_t times)
{
    for (std::size_t boot = 0; boot < times; ++boot) {
        bootAfter(history, kind);
    }
}

/// Runs a boot that reaches the stability point and confirms itself.
// uses-cert: stamp GOLD 78D0-6905-C1A1-3DF7
void stableBoot(fakes::FakeResetHistory& history)
{
    boot::BootLoopGuard guard(history, boot::kMaxAbnormalResets);
    static_cast<void>(guard.onStable());
}

}  // namespace

/// Fixture with an empty reset history.
// uses-cert: stamp GOLD C4DF-8580-DE78-A8F5
class BootLoopGuardTest : public ::testing::Test {
protected:
    fakes::CallLog log_;
    fakes::FakeResetHistory history_{log_};
};

// uses-cert: stamp GOLD 335F-7EBE-0ED8-7CB7
TEST_F(BootLoopGuardTest, FirstAbnormalBootContinues)
{
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
}

// uses-cert: stamp GOLD 29F3-C850-A8FB-70C4
TEST_F(BootLoopGuardTest, BootsBelowTheLimitContinue)
{
    for (std::size_t boot = 0; boot < kBootsBelowLimit; ++boot) {
        EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
                  boot::GuardAction::ContinueBoot);
    }
}

// uses-cert: stamp GOLD EEC0-26D4-BDD0-9383
TEST_F(BootLoopGuardTest, AbnormalBootAtTheLimitGoesToSafe)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::GoToSafe);
}

/// A reset whose cause the history does not name is still a fault: if it
/// were ignored, a boot loop caused by it would never reach the safe image.
// uses-cert: stamp GOLD EBDE-4443-DE63-44AB
TEST_F(BootLoopGuardTest, UnknownResetCountsAsAbnormal)
{
    repeatBoots(history_, boot::ResetKind::Other, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Other).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD B89A-9FC4-0686-0D17
TEST_F(BootLoopGuardTest, WatchdogBootAtTheLimitGoesToSafe)
{
    repeatBoots(history_, boot::ResetKind::Watchdog, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Watchdog).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD B76A-F9E2-EBED-1741
TEST_F(BootLoopGuardTest, SoftwareResetDoesNotCountNorClear)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    repeatBoots(history_, boot::ResetKind::Software, 1);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD 3805-D795-14D0-B362
TEST_F(BootLoopGuardTest, PowerOnResetDoesNotCountNorClear)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    repeatBoots(history_, boot::ResetKind::PowerOn, 1);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::GoToSafe);
}

// uses-cert: stamp GOLD 3BC1-5FF4-6FA8-53CA
TEST_F(BootLoopGuardTest, StableBootClearsTheCount)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    stableBoot(history_);
    EXPECT_EQ(history_.abnormalCount().value(), 0);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
}

// uses-cert: stamp GOLD F6D5-91D4-F12D-F647
TEST_F(BootLoopGuardTest, CounterStartsOverAfterGoingToSafe)
{
    repeatBoots(history_, boot::ResetKind::Panic, boot::kMaxAbnormalResets);
    EXPECT_EQ(history_.abnormalCount().value(), 0);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
}

// uses-cert: stamp GOLD B461-0165-B0FE-C94F
TEST_F(BootLoopGuardTest, FailedWriteBelowTheLimitContinuesAndIsReported)
{
    history_.failWrites();
    const boot::BootLoopGuard guard =
        bootAfter(history_, boot::ResetKind::Panic);
    EXPECT_EQ(guard.action(), boot::GuardAction::ContinueBoot);
    ASSERT_FALSE(guard.historyError().has_value());
    EXPECT_EQ(guard.historyError().error(), boot::HistoryError::WriteFailed);
}

// uses-cert: stamp GOLD 107E-A866-534D-77F0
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

// uses-cert: stamp GOLD 79A3-324F-C414-F176
TEST_F(BootLoopGuardTest, SuccessfulWriteIsReportedAsNoError)
{
    const boot::BootLoopGuard guard =
        bootAfter(history_, boot::ResetKind::Panic);
    EXPECT_TRUE(guard.historyError().has_value());
}

/// A clear that the storage refuses is returned to be tried again, and is
/// not a failure of the history of this boot.
// uses-cert: stamp GOLD E473-D391-D2F5-0CF3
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
// uses-cert: stamp GOLD DCE6-09CD-E2E7-D16F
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
// uses-cert: stamp GOLD 5053-DC58-0782-32E0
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
// uses-cert: stamp GOLD AF56-4F86-B90F-8816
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
// uses-cert: stamp GOLD 2527-18C8-B02E-B94F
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
// uses-cert: stamp GOLD 80AA-0138-759B-6E84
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
// uses-cert: stamp GOLD 9B13-EC61-13AC-824C
TEST_F(BootLoopGuardTest, FreshGuardHasRecordedNothing)
{
    boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
    EXPECT_FALSE(guard.bootWasRecorded());
}

/// A counter write that succeeds in this boot is the proof that it recorded.
// uses-cert: stamp GOLD 6613-32D8-F393-EC72
TEST_F(BootLoopGuardTest, SuccessfulWriteRecordsTheBoot)
{
    EXPECT_TRUE(bootAfter(history_, boot::ResetKind::Panic).bootWasRecorded());
}

/// A counter write that fails leaves the boot unrecorded.
// uses-cert: stamp GOLD 0F7E-DE92-A1FC-546E
TEST_F(BootLoopGuardTest, FailedWriteLeavesTheBootUnrecorded)
{
    history_.failWrites();
    EXPECT_FALSE(
        bootAfter(history_, boot::ResetKind::Panic).bootWasRecorded());
}

/// A boot after a normal reset still stores the unchanged counter, so it is
/// recorded. Updated by the Architect's decision that every boot writes the
/// counter; the earlier version expected no write after a normal reset.
// uses-cert: stamp GOLD 2E01-8EC5-882F-5065
TEST_F(BootLoopGuardTest, NormalBootRewritesTheCounterAndIsRecorded)
{
    EXPECT_TRUE(
        bootAfter(history_, boot::ResetKind::Software).bootWasRecorded());
}
