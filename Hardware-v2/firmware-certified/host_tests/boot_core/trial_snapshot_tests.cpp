// uses-cert: stamp-file GOLD 6F61-96CD-4355-8CB0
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
// uses-cert: stamp GOLD 9BDA-4B68-CBA7-0E13
std::vector<boot::CheckId> allChecks()
{
    return {fixtures::kAllChecks.begin(), fixtures::kAllChecks.end()};
}

}  // namespace

/// Fixture with a confirm cycle that publishes to the snapshot's cells.
// uses-cert: stamp GOLD 60F8-F91A-5C99-7F18
class TrialSnapshotTest : public ::testing::Test {
protected:
    /// Runs one cycle step at the given uptime.
    // uses-cert: stamp GOLD 9314-4D91-72B7-879F
    void stepAt(core::Delay<core::ms> now)
    {
        static_cast<void>(cycle_->step(at(now)));
    }

    /// The snapshot at the given uptime.
    // uses-cert: stamp GOLD 14F1-49EB-FD9F-0D86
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
                             board_.conditions()},
        boot::kConfirmAnalogWindow};
};

/// Before the cycle has run nothing is matured and every check is pending.
// uses-cert: stamp GOLD E8D9-4F6A-001F-2028
TEST_F(TrialSnapshotTest, AtTheStartNothingIsMaturedAndEveryCheckPends)
{
    const boot::TrialSnapshot trial = snapshotAt(kStart);
    EXPECT_EQ(trial.audio.value(), 0);
    EXPECT_EQ(trial.pending, allChecks());
}

/// Half way through the hour the seconds are those matured.
// uses-cert: stamp GOLD 5A24-7AC1-A693-F3F8
TEST_F(TrialSnapshotTest, HalfWayTheMaturedSecondsAreTold)
{
    selfTest_.setReport(fixtures::passedReport());
    board_.analog.powerOn();
    stepAt(kStart);
    EXPECT_EQ(snapshotAt(boot_test::kHalfHourMs).audio, boot_test::kHalfHour);
}

/// The count never goes past the time the trial needs.
// uses-cert: stamp GOLD 3A78-7D39-42C5-42D2
TEST_F(TrialSnapshotTest, TheSecondsStopAtTheConfirmWindow)
{
    selfTest_.setReport(fixtures::passedReport());
    board_.analog.powerOn();
    stepAt(kStart);
    EXPECT_EQ(snapshotAt(boot_test::kTwoHoursMs).audio,
              boot::kConfirmAnalogWindow);
}

/// With the analog domain off nothing is matured.
// uses-cert: stamp GOLD 5927-6CC4-581C-C1B3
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
// uses-cert: stamp GOLD 0841-6B0A-206B-0FBE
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
// uses-cert: stamp GOLD 2441-D2BC-9C78-3D84
TEST_F(TrialSnapshotTest, ACheckThatStopsPassingPendsAgain)
{
    board_.progress.publishChecks(fixtures::passedReport());
    EXPECT_TRUE(snapshotAt(kStart).pending.empty());
    board_.progress.publishChecks(boot::SelfTestReport{});
    EXPECT_EQ(snapshotAt(kStart).pending, allChecks());
}

/// A confirmed image reads as a whole window with nothing pending.
// uses-cert: stamp GOLD FA63-156D-9E54-0090
TEST_F(TrialSnapshotTest, AConfirmedImageHasNothingLeftToDo)
{
    board_.image.setState(boot::BootImageState::Valid);
    const boot::TrialSnapshot trial = snapshotAt(kStart);
    EXPECT_EQ(trial.audio, boot::kConfirmAnalogWindow);
    EXPECT_TRUE(trial.pending.empty());
}

/// The snapshot is read by another task while the checks are published.
// uses-cert: stamp GOLD 3248-D63D-2163-0742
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
