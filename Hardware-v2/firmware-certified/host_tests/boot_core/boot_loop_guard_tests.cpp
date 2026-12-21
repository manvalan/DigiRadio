// uses-cert: stamp-file GOLD A5A2-6670-4D7E-1F4C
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

namespace {

/// Abnormal boots in a row that still continue: one less than the limit.
constexpr std::size_t kBootsBelowLimit = boot::kMaxAbnormalResets - 1;

/// Reset history kept in memory, with switchable write failures.
// uses-cert: stamp GOLD 4C88-F715-6378-0E5F
class FakeResetHistory : public boot::IResetHistory {
public:
    /// Sets the cause of the reset that the next boot will see.
    // uses-cert: stamp GOLD 8420-9964-204D-D0FA
    void setLastReset(boot::ResetKind kind) noexcept { reset_ = kind; }

    /// Makes every later write of the counter fail.
    // uses-cert: stamp GOLD 414D-238D-9941-2AF3
    void failWrites() noexcept { writesFail_ = true; }

    /// Cause of the reset that started the current boot.
    // uses-cert: stamp GOLD CB66-4EAF-1859-7482
    boot::ResetKind lastReset() const noexcept override { return reset_; }

    /// Abnormal resets in a row, as last stored.
    // uses-cert: stamp GOLD 2496-91B1-0F04-4BAA
    std::uint8_t abnormalCount() const noexcept override { return count_; }

    /// Stores the counter unless writes were set to fail.
    // uses-cert: stamp GOLD 4C3F-1DF1-FD8C-ED8E
    std::expected<void, boot::HistoryError> storeAbnormalCount(
        std::uint8_t count) noexcept override
    {
        if (writesFail_) {
            return std::unexpected(boot::HistoryError::WriteFailed);
        }
        count_ = count;
        return {};
    }

private:
    boot::ResetKind reset_ = boot::ResetKind::PowerOn;
    std::uint8_t count_ = 0;
    bool writesFail_ = false;
};

/// Runs one boot after a reset of the given cause and returns its guard.
// uses-cert: stamp GOLD 5D82-89F3-1D61-E269
boot::BootLoopGuard bootAfter(FakeResetHistory& history,
                              boot::ResetKind kind)
{
    history.setLastReset(kind);
    boot::BootLoopGuard guard(history, boot::kMaxAbnormalResets);
    guard.recordBoot();
    return guard;
}

/// Runs the given number of boots after the same kind of reset.
// uses-cert: stamp GOLD 273A-8C7A-58F1-3E73
void repeatBoots(FakeResetHistory& history, boot::ResetKind kind,
                 std::size_t times)
{
    for (std::size_t boot = 0; boot < times; ++boot) {
        bootAfter(history, kind);
    }
}

/// Runs a boot that reaches the stability point and confirms itself.
// uses-cert: stamp GOLD 9E26-01B5-7600-13F7
void stableBoot(FakeResetHistory& history)
{
    boot::BootLoopGuard guard(history, boot::kMaxAbnormalResets);
    guard.onStable();
}

}  // namespace

/// Fixture with an empty reset history.
// uses-cert: stamp GOLD D9A1-15E3-50C2-095D
class BootLoopGuardTest : public ::testing::Test {
protected:
    FakeResetHistory history_;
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

// uses-cert: stamp GOLD 813C-C46C-B5A5-2B0C
TEST_F(BootLoopGuardTest, BrownoutCountsAsAbnormal)
{
    repeatBoots(history_, boot::ResetKind::Brownout, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Brownout).action(),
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

// uses-cert: stamp GOLD 5263-F44A-EAB5-311F
TEST_F(BootLoopGuardTest, StableBootClearsTheCount)
{
    repeatBoots(history_, boot::ResetKind::Panic, kBootsBelowLimit);
    stableBoot(history_);
    EXPECT_EQ(history_.abnormalCount(), 0);
    EXPECT_EQ(bootAfter(history_, boot::ResetKind::Panic).action(),
              boot::GuardAction::ContinueBoot);
}

// uses-cert: stamp GOLD 340F-FA42-76CC-39B7
TEST_F(BootLoopGuardTest, CounterStartsOverAfterGoingToSafe)
{
    repeatBoots(history_, boot::ResetKind::Panic, boot::kMaxAbnormalResets);
    EXPECT_EQ(history_.abnormalCount(), 0);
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

// uses-cert: stamp GOLD 163C-2A61-0823-2C6C
TEST_F(BootLoopGuardTest, FailedClearOnStableBootIsReported)
{
    repeatBoots(history_, boot::ResetKind::Panic, 1);
    history_.failWrites();
    boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
    guard.onStable();
    ASSERT_FALSE(guard.historyError().has_value());
    EXPECT_EQ(guard.historyError().error(), boot::HistoryError::WriteFailed);
}

/// Three presses of the RESET button in a row never send the device to the
/// safe image: an external reset is a normal reset.
// uses-cert: stamp GOLD FB04-62AD-DEE5-E689
TEST_F(BootLoopGuardTest, ThreeResetPressesDoNotGoToSafe)
{
    const boot::ResetKind press =
        boot::mapResetReason(boot::RawResetReason::External);
    repeatBoots(history_, press, boot::kMaxAbnormalResets);
    EXPECT_EQ(history_.abnormalCount(), 0);
    EXPECT_EQ(bootAfter(history_, press).action(),
              boot::GuardAction::ContinueBoot);
}

/// Three brownouts in a row do send the device to the safe image: a brownout
/// is a fault that can repeat on every boot.
// uses-cert: stamp GOLD 16B1-0041-9751-BA51
TEST_F(BootLoopGuardTest, ThreeBrownoutsGoToSafe)
{
    const boot::ResetKind brownout =
        boot::mapResetReason(boot::RawResetReason::Brownout);
    repeatBoots(history_, brownout, kBootsBelowLimit);
    EXPECT_EQ(bootAfter(history_, brownout).action(),
              boot::GuardAction::GoToSafe);
}
