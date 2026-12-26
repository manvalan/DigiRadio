// uses-cert: stamp-file GOLD 9C9A-7A52-5D88-2D50
/// @file
/// Host tests of the trial snapshot: the matured analog-on time and the
/// pending checks, as the confirm cycle publishes them.

#include <atomic>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/trial_snapshot.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

constexpr core::Delay<core::ms> kStart{0};

/// Every check there is, as the pending list names them at the start.
// uses-cert: stamp GOLD 64D1-7E03-5FFC-F57C
std::vector<boot::CheckId> allChecks()
{
    return {fixtures::kAllChecks.begin(), fixtures::kAllChecks.end()};
}

}  // namespace

/// Fixture with a confirm cycle that publishes to the snapshot's cells.
// uses-cert: stamp GOLD E3C7-2672-A2E7-1DD8
class TrialSnapshotTest : public ::testing::Test {
protected:
    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD AADE-D338-8448-69BA
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle_->step(at(now)));
    }

    /// The snapshot at the given uptime.
    // uses-cert: stamp GOLD 8E79-3C6E-6149-12BF
    [[nodiscard]] boot::TrialSnapshot snapshotAt(
        core::Delay<core::ms> now) const
    {
        return boot::trialSnapshot(board_.window, board_.progress, at(now));
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation board_;
    std::optional<boot::ConfirmCycle> cycle_{
        std::in_place,
        boot::ConfirmSources{health_, selfTest_, control_,
                             board_.conditions(), board_.switchNote},
        boot::kConfirmAnalogWindow};
};

/// Before the cycle has run nothing is matured and every check is pending.
// uses-cert: stamp GOLD 15CC-37A7-44B5-2489
TEST_F(TrialSnapshotTest, AtTheStartNothingIsMaturedAndEveryCheckPends)
{
    const boot::TrialSnapshot trial = snapshotAt(kStart);
    EXPECT_EQ(trial.audio.value(), 0);
    EXPECT_EQ(trial.pending, allChecks());
}

/// Half way through the hour the seconds are those matured.
// uses-cert: stamp GOLD 790B-6025-CF45-5F2D
TEST_F(TrialSnapshotTest, HalfWayTheMaturedSecondsAreTold)
{
    selfTest_.setReport(fixtures::passedReport());
    board_.analog.powerOn();
    stepAt(kStart);
    EXPECT_EQ(snapshotAt(boot_test::kHalfHourMs).audio, boot_test::kHalfHour);
}

/// The count never goes past the time the trial needs.
// uses-cert: stamp GOLD B8B5-615A-5821-15B4
TEST_F(TrialSnapshotTest, TheSecondsStopAtTheConfirmWindow)
{
    selfTest_.setReport(fixtures::passedReport());
    board_.analog.powerOn();
    stepAt(kStart);
    EXPECT_EQ(snapshotAt(boot_test::kTwoHoursMs).audio,
              boot::kConfirmAnalogWindow);
}

/// With the analog domain off nothing is matured.
// uses-cert: stamp GOLD D33B-97ED-F0EC-2CA0
TEST_F(TrialSnapshotTest, WithTheAnalogDomainOffNothingIsMatured)
{
    selfTest_.setReport(fixtures::passedReport());
    board_.analog.powerOn();
    stepAt(kStart);
    board_.analog.powerOff();
    stepAt(boot_test::kHalfHourMs);
    EXPECT_EQ(snapshotAt(boot_test::kHalfHourMs).audio.value(), 0);
}

/// A passed check leaves the pending list; the others stay.
// uses-cert: stamp GOLD C21D-CE37-8073-FF87
TEST_F(TrialSnapshotTest, APassedCheckIsNoLongerPending)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    report.record(boot::CheckId::Peripherals, boot::CheckResult::NotRun);
    selfTest_.setReport(report);
    stepAt(kStart);
    const std::vector<boot::CheckId> expected{boot::CheckId::Wifi,
                                              boot::CheckId::Peripherals};
    EXPECT_EQ(snapshotAt(kStart).pending, expected);
}

/// A check that passed and then fails is pending again.
// uses-cert: stamp GOLD C1A6-0C1F-E5A3-C189
TEST_F(TrialSnapshotTest, ACheckThatStopsPassingPendsAgain)
{
    board_.progress.publishChecks(fixtures::passedReport());
    EXPECT_TRUE(snapshotAt(kStart).pending.empty());
    board_.progress.publishChecks(boot::SelfTestReport{});
    EXPECT_EQ(snapshotAt(kStart).pending, allChecks());
}

/// A confirmed image reads as a whole window with nothing pending.
// uses-cert: stamp GOLD 5F98-DF0C-612E-4BD0
TEST_F(TrialSnapshotTest, AConfirmedImageHasNothingLeftToDo)
{
    board_.image.setState(boot::BootImageState::Valid);
    const boot::TrialSnapshot trial = snapshotAt(kStart);
    EXPECT_EQ(trial.audio, boot::kConfirmAnalogWindow);
    EXPECT_TRUE(trial.pending.empty());
}

/// The snapshot is read by another task while the checks are published.
// uses-cert: stamp GOLD 944D-904B-1AE0-E9F2
TEST_F(TrialSnapshotTest, ItIsReadWhileTheChecksArePublished)
{
    std::atomic<bool> done = false;
    std::thread writer([this, &done] {
        for (std::uint32_t i = 0; i < boot_test::kConcurrentRounds; ++i) {
            board_.progress.publishChecks(fixtures::passedReport());
        }
        done = true;
    });
    while (!done) {
        static_cast<void>(snapshotAt(kStart));
    }
    writer.join();
    EXPECT_TRUE(snapshotAt(kStart).pending.empty());
}

/// Changed by the v0.14.2: a short window matured at five minutes and then
/// waited for the ten minutes of the guard. Under a Release consent the boot
/// is stable at five minutes too, so nothing waits for the boot.
// uses-cert: stamp GOLD 8D07-FE2A-8268-B646
TEST_F(TrialSnapshotTest, AShortWindowWaitsForTheFiveMinutesThenForTheSite)
{
    selfTest_.setReport(fixtures::passedReport());
    board_.analog.powerOn();
    stepAt(kStart);
    board_.progress.publishChecks(fixtures::passedReport());
    board_.progress.publishWindow(boot::ConsentScope::Release,
                                  boot::kReleaseAnalogWindow);
    EXPECT_EQ(snapshotAt(boot_test::kJustUnderReleaseStableMs).waiting,
              boot::TrialWaiting::Listening);
    EXPECT_EQ(snapshotAt(boot_test::kReleaseStableMs).waiting,
              boot::TrialWaiting::Site);
}

/// The stable uptime of each scope.
// uses-cert: stamp GOLD 1921-89E1-0B18-AF0D
TEST(StableUptime, FiveMinutesForAReleaseTenForATrial)
{
    EXPECT_EQ(boot::stableUptimeFor(boot::ConsentScope::Release),
              boot::kReleaseStableUptime);
    EXPECT_EQ(boot::stableUptimeFor(boot::ConsentScope::Trial),
              boot::kGuardStableUptime);
}

/// A Required check missing in one report and back in the next clears the
/// fault, and a failed rejection wins over it for the whole boot.
// uses-cert: stamp GOLD 1236-B8DD-C4AE-3277
TEST_F(TrialSnapshotTest, TheMissingCheckClearsAndTheFailedRejectionStays)
{
    boot::SelfTestReport missing = fixtures::passedReport();
    missing.record(boot::CheckId::Peripherals, boot::CheckResult::Failed);
    board_.progress.publishChecks(missing);
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::MissingRequired);
    board_.progress.publishChecks(fixtures::passedReport());
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::None);
    board_.progress.publishChecks(missing);
    board_.progress.publishRejectFailure();
    board_.progress.publishChecks(fixtures::passedReport());
    EXPECT_EQ(board_.progress.fault(), boot::ConfirmFault::RejectFailed);
}
