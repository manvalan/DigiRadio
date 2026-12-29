// uses-cert: stamp-file GOLD F7DD-63C7-4372-205A
/// @file
/// Host tests of the loop of the radio task, without FreeRTOS.

#include <gtest/gtest.h>

#include "radio/rds_job.hpp"
#include "radio_task_rig.hpp"
#include "radio_shell/task_period_constants.hpp"
#include "fake_band.hpp"
#include "scan_test_constants.hpp"
#include "service_rig.hpp"
#include "service_test_constants.hpp"
#include "tune_commands.hpp"

namespace {

using radio_shell::kRefreshPeriod;
namespace command = radio::command;
using radio_shell_test::Rig;

/// Runs while the clock is below the limit.
// uses-cert: stamp GOLD E59B-6E72-8102-133B
class Until final : public boot::IRunCondition {
public:
    // uses-cert: stamp GOLD 959F-5966-18C7-FB35
    Until(const core::IMonotonicClock& clock, std::uint64_t limit) noexcept
        : clock_(clock), limit_(limit)
    {
    }

    // uses-cert: stamp GOLD 2BA5-6BCB-3A6F-69D9
    [[nodiscard]] bool keepRunning() const override
    {
        return clock_.now().fromOrigin() <
               core::Delay<core::ms>{static_cast<std::int64_t>(limit_)};
    }

private:
    const core::IMonotonicClock& clock_;
    std::uint64_t limit_;
};

// uses-cert: stamp GOLD 210F-5880-B027-C886
TEST(RadioTask, RefreshesOncePerPeriod)
{
    Rig rig;
    rig.task.step();
    const std::size_t first = rig.radio.seams.alive.beats;
    rig.task.step();
    EXPECT_EQ(rig.radio.bench.time.now().fromOrigin(), kRefreshPeriod);
    EXPECT_EQ(rig.radio.seams.alive.beats, first);
    rig.task.step();
    EXPECT_EQ(rig.radio.seams.alive.beats, first + 1);
}

// uses-cert: stamp GOLD 39D1-1BBA-91F6-AC44
TEST(RadioTask, RefreshesUnderAStreamOfCommands)
{
    Rig rig;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    ASSERT_TRUE(rig.call(command::StopService{}));
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.radio.bench.journal.clear();
    rig.task.step();
    const std::vector<std::uint32_t> refresh = {radio_test::kSeenFmRsq,
                                                radio_test::kSeenFmAcf};
    EXPECT_EQ(rig.radio.opcodes(), refresh);
}

// uses-cert: stamp GOLD 49D7-F2FC-FEEB-7B2C
TEST(RadioTask, PublishesTheListBeforeTheReplyAndWithdrawsIt)
{
    Rig rig;
    const auto channel =
        *radio::DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.call(command::TuneDab{channel, radio::TuneOrigin::Person}));
    EXPECT_FALSE(rig.boxes.lists.catalog().has_value());
    rig.radio.chip.replies().announceList();
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.task.step();
    ASSERT_TRUE(rig.boxes.lists.catalog().has_value());
    ASSERT_TRUE(rig.call(command::TuneDab{channel, radio::TuneOrigin::Person}));
    EXPECT_FALSE(rig.boxes.lists.catalog().has_value());
}

// uses-cert: stamp GOLD 8FA3-463F-7529-34B4
TEST(RadioTask, RunsWhileToldTo)
{
    Rig rig;
    const Until until{rig.radio.bench.time,
                      static_cast<std::uint64_t>(
                          (kRefreshPeriod + kRefreshPeriod).value())};
    rig.task.run(until);
    EXPECT_GE(rig.radio.bench.time.now().fromOrigin(), kRefreshPeriod);
}

/// With the analog side off the periodic refresh drives neither RSTB nor
/// the bus.
// uses-cert: stamp GOLD 61FB-589E-6F9B-2396
TEST(RadioTask, RefreshWithTheAnalogSideOffTouchesNothing)
{
    Rig rig;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    rig.radio.seams.analog.on = false;
    const std::size_t transfers = rig.radio.chip.transfers();
    rig.radio.bench.journal.clear();
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.task.step();
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.task.step();
    EXPECT_EQ(rig.radio.chip.transfers(), transfers);
    for (const auto& event : rig.radio.bench.journal) {
        EXPECT_NE(event.step, radio_test::Step::Rstb);
    }
}

/// A job that is always due does not starve the commands.
// uses-cert: stamp GOLD 1DDD-F7E1-DC89-E48D
TEST(RadioTask, ACommandPassesUnderAJobThatIsAlwaysDue)
{
    Rig rig;
    rig.activities.alwaysDue = true;
    EXPECT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    EXPECT_TRUE(rig.call(command::StopService{}));
    EXPECT_GT(rig.activities.runs, 0);
}

// uses-cert: stamp GOLD AD13-D1DC-A3DD-FE9A
TEST(RadioTask, TheActivitiesFollowEveryCommand)
{
    Rig rig;
    rig.task.step();
    const int refreshed = rig.activities.followed;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    EXPECT_GT(rig.activities.followed, refreshed);
}

/// A task with a seek under way on a slow band.
// uses-cert: stamp GOLD 11DE-266B-0FD2-15E9
struct SeekingTask : Rig {
    // uses-cert: stamp GOLD A888-41E7-E011-4CFB
    SeekingTask()
    {
        radio.chip.replies().air().fm = &band;
        band.air(radio_test::kMidStation);
        band.slowDown(radio_test::kSlowLooks);
        const radio::ScanRequest seek{
            .kind = radio::ScanKind::Seek,
            .budget = radio_test::kAmpleBudget};
        started = call(command::StartScan{seek});
    }

    /// Whether the seek still runs.
    // uses-cert: stamp GOLD 1455-F39F-AAF0-857D
    [[nodiscard]] bool scanning() const
    {
        return radio.service.scanActivity() == radio::ScanActivity::Running;
    }

    /// Steps until the seek ends, at most kMostTurns times.
    // uses-cert: stamp GOLD 620D-3BD2-1F54-2CF6
    void stepToEnd()
    {
        for (std::size_t turn = 0;
             turn < radio_test::kMostTurns && scanning(); ++turn) {
            task.step();
        }
    }

    radio_test::FakeBand band;
    bool started = false;
};

// uses-cert: stamp GOLD 9FBC-1713-ECF9-0111
TEST(RadioTaskScan, givesTheScanItsTurnsUntilItEnds)
{
    SeekingTask rig;
    ASSERT_TRUE(rig.started);

    rig.stepToEnd();

    EXPECT_FALSE(rig.scanning());
    EXPECT_EQ(rig.radio.seams.scans.box.report().state,
              radio::ScanState::Done);
}

/// R10: the station the seek stays on is stamped, with the automatic
/// capacitor of the seek, when the seek ends.
// uses-cert: stamp GOLD 335B-CBB4-5BD1-8997
TEST(RadioTaskScan, stampsTheStationTheSeekStaysOn)
{
    SeekingTask rig;
    ASSERT_TRUE(rig.started);
    EXPECT_FALSE(rig.boxes.tunes.lastTune().has_value());

    rig.stepToEnd();

    ASSERT_TRUE(rig.boxes.tunes.lastTune().has_value());
    EXPECT_EQ(rig.boxes.tunes.lastTune()->since.value(), 0);
    EXPECT_EQ(rig.boxes.tunes.lastTune()->capacitor.chipValue(),
              radio::AntennaCapacitor::automatic().chipValue());
}

/// R10: the return to the station at the end of a scan is stamped with
/// the automatic capacitor, in place of the forced one of the tune.
// uses-cert: stamp GOLD 342E-8B60-089C-33A4
TEST(RadioTaskScan, stampsTheReturnAfterAScan)
{
    Rig rig;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.call(radio_test::forcedDabTune()));
    ASSERT_TRUE(rig.call(command::StartScan{
        {.kind = radio::ScanKind::Seek,
         .budget = radio_test::kAmpleBudget}}));

    EXPECT_TRUE(rig.call(command::CancelScan{}));

    ASSERT_TRUE(rig.boxes.tunes.lastTune().has_value());
    EXPECT_EQ(rig.boxes.tunes.lastTune()->capacitor.chipValue(),
              radio::AntennaCapacitor::automatic().chipValue());
}

// uses-cert: stamp GOLD 9DBC-E103-0C8D-0480
TEST(RadioTaskScan, takesACommandBeforeTheNextTurn)
{
    SeekingTask rig;
    rig.task.step();

    EXPECT_TRUE(rig.call(command::CancelScan{}));

    EXPECT_FALSE(rig.scanning());
}

}  // namespace

/// The RDS a job read is published again after a command.
// uses-cert: stamp GOLD 8402-4D67-DE0D-1EEE
TEST(RadioTask, PublishesTheRds)
{
    Rig rig;
    radio::RdsBox polled;
    radio::RdsJob job{polled};
    rig.radio.chip.replies().answerWith(radio_test::kSeenFmRds,
                                        radio_test::kRdsNamedPi);
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    ASSERT_TRUE(rig.radio.service.poll(job));
    ASSERT_TRUE(rig.radio.service.poll(job));
    ASSERT_TRUE(rig.call(command::StopService{}));
    EXPECT_TRUE(rig.boxes.programmes.snapshot().station.programId.has_value());
}

/// R10: the task stamps a tune that worked, with the capacitor it asked;
/// a command that is not a tune leaves the stamp.
// uses-cert: stamp GOLD B6DE-3256-5E22-0A75
TEST(RadioTask, StampsTheTunesThatWork)
{
    Rig rig;
    const auto channel =
        *radio::DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Dab}));
    EXPECT_FALSE(rig.boxes.tunes.lastTune().has_value());

    ASSERT_TRUE(rig.call(command::TuneDab{channel, radio::TuneOrigin::Person}));
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.task.step();

    ASSERT_TRUE(rig.boxes.tunes.lastTune().has_value());
    EXPECT_GE(rig.boxes.tunes.lastTune()->since, kRefreshPeriod);
    EXPECT_EQ(rig.boxes.tunes.lastTune()->capacitor.chipValue(),
              radio::AntennaCapacitor::automatic().chipValue());
}
