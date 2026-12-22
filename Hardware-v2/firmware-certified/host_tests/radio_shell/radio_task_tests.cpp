// uses-cert: stamp-file GOLD 1F9B-7BA9-2B11-04C1
/// @file
/// Host tests of the loop of the radio task, without FreeRTOS.

#include <functional>
#include <utility>

#include <gtest/gtest.h>

#include "mailbox_test_constants.hpp"
#include "radio/rds_job.hpp"
#include "radio_shell/radio_task.hpp"
#include "radio_shell/task_period_constants.hpp"
#include "fake_band.hpp"
#include "scan_test_constants.hpp"
#include "service_rig.hpp"
#include "service_test_constants.hpp"

namespace {

using radio_shell::kRefreshPeriod;
namespace command = radio::command;

/// A wait for work lets the time of the bench pass, after running once what
/// the test hooked in; a wait for a reply runs the hook too.
// uses-cert: stamp GOLD A83B-4848-3122-8BAF
class BenchSignals final : public radio_shell::IRadioSignals {
public:
    // uses-cert: stamp GOLD 0FCB-538D-C18D-AAFA
    explicit BenchSignals(radio_test::FakeRadioTime& time) noexcept
        : time_(time)
    {
    }

    // uses-cert: stamp GOLD 0694-DCFB-B8EA-5B52
    void raiseWork() override {}

    // uses-cert: stamp GOLD 11B8-0395-1823-AAD8
    void waitWork(core::Delay<core::ms> most) override { pass(most); }

    // uses-cert: stamp GOLD 7C7B-A056-4E22-5CA4
    void raiseReply(radio_shell::ReplySlot) override {}

    // uses-cert: stamp GOLD C349-F119-9A95-73A8
    void waitReply(radio_shell::ReplySlot, core::Delay<core::ms> most) override
    {
        pass(most);
    }

    std::function<void()> duringWait;

private:
    // uses-cert: stamp GOLD ABF9-8EB9-96A1-539F
    void pass(core::Delay<core::ms> most)
    {
        if (auto hook = std::exchange(duringWait, {})) {
            hook();
            return;
        }
        time_.wait(most);
    }

    radio_test::FakeRadioTime& time_;
};

/// Activities whose job is due when the test says, and only counted.
// uses-cert: stamp GOLD BD8E-27F9-1026-9471
class FakeActivities final : public radio::IRadioActivities {
public:
    // uses-cert: stamp GOLD 6662-F0FD-C7AF-02F7
    explicit FakeActivities(const core::IMonotonicClock& clock) noexcept
        : clock_(clock)
    {
    }

    // uses-cert: stamp GOLD BEA5-7605-0BFC-FA7F
    void afterCommand(radio::RadioService&) override { ++followed; }

    // uses-cert: stamp GOLD E6C8-0CAB-97B3-BD55
    void runDue(radio::RadioService&) override { ++runs; }

    // uses-cert: stamp GOLD E4D4-9612-F7E0-58D8
    [[nodiscard]] core::Instant<core::ms> nextDue() const override
    {
        const core::Delay<core::ms> later =
            kRefreshPeriod + kRefreshPeriod;
        return alwaysDue ? clock_.now() : clock_.now() + later;
    }

    bool alwaysDue{false};
    int runs{0};
    int followed{0};

private:
    const core::IMonotonicClock& clock_;
};

/// The task over a service on the bench.
// uses-cert: stamp GOLD BDAD-9844-0FF5-7809
struct Rig {
    radio_test::ServiceRig radio;
    BenchSignals signals{radio.bench.time};
    radio_shell::RadioMailbox mailbox{signals, radio.bench.time};
    radio::ServiceListBox lists;
    FakeActivities activities{radio.bench.time};
    radio::RdsBox programmes;
    radio_shell::RadioTask task{{radio.service, mailbox, lists,
                                 radio.bench.time, activities, programmes}};

    /// Submits, with the task stepping while the caller waits: twice at
    /// most, as the first turn may be a refresh.
    // uses-cert: stamp GOLD 70F6-CBD2-ABF0-2EC3
    [[nodiscard]] bool call(const radio::RadioCommand& command)
    {
        signals.duringWait = [this] {
            task.step();
            signals.duringWait = [this] { task.step(); };
        };
        const core::Instant<core::ms> deadline =
            radio.bench.time.now() +
            core::Delay<core::ms>{radio_shell_test::kLaterMs};
        const auto reply = mailbox.submit(command, deadline);
        signals.duringWait = {};
        return reply.has_value() && reply->outcome.has_value();
    }
};

/// Runs while the clock is below the limit.
// uses-cert: stamp GOLD 39D5-E042-1621-1A52
class Until final : public boot::IRunCondition {
public:
    // uses-cert: stamp GOLD B251-AA87-1225-FA25
    Until(const core::IMonotonicClock& clock, std::uint64_t limit) noexcept
        : clock_(clock), limit_(limit)
    {
    }

    // uses-cert: stamp GOLD 5A93-CF5D-9543-7AEF
    [[nodiscard]] bool keepRunning() const override
    {
        return clock_.now().fromOrigin() <
               core::Delay<core::ms>{static_cast<std::int64_t>(limit_)};
    }

private:
    const core::IMonotonicClock& clock_;
    std::uint64_t limit_;
};

// uses-cert: stamp GOLD B07D-BFFD-29B3-D61D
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

// uses-cert: stamp GOLD A812-C4BE-C201-EABA
TEST(RadioTask, RefreshesUnderAStreamOfCommands)
{
    Rig rig;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    ASSERT_TRUE(rig.call(command::StopService{}));
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.radio.bench.journal.clear();
    rig.task.step();
    const std::vector<std::uint32_t> refresh = {radio_test::kSeenFmRsq};
    EXPECT_EQ(rig.radio.opcodes(), refresh);
}

// uses-cert: stamp GOLD F2A5-713E-03F0-1171
TEST(RadioTask, PublishesTheListBeforeTheReplyAndWithdrawsIt)
{
    Rig rig;
    const auto channel =
        *radio::DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.call(command::TuneDab{channel}));
    EXPECT_FALSE(rig.lists.catalog().has_value());
    rig.radio.chip.replies().announceList();
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.task.step();
    ASSERT_TRUE(rig.lists.catalog().has_value());
    ASSERT_TRUE(rig.call(command::TuneDab{channel}));
    EXPECT_FALSE(rig.lists.catalog().has_value());
}

// uses-cert: stamp GOLD 49AA-9DE5-8CD6-F5A1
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
// uses-cert: stamp GOLD 11D9-1268-ECF1-780E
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
// uses-cert: stamp GOLD EB1C-039C-434C-E917
TEST(RadioTask, ACommandPassesUnderAJobThatIsAlwaysDue)
{
    Rig rig;
    rig.activities.alwaysDue = true;
    EXPECT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    EXPECT_TRUE(rig.call(command::StopService{}));
    EXPECT_GT(rig.activities.runs, 0);
}

// uses-cert: stamp GOLD 4FC0-54BC-44A7-0BAB
TEST(RadioTask, TheActivitiesFollowEveryCommand)
{
    Rig rig;
    rig.task.step();
    const int refreshed = rig.activities.followed;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    EXPECT_GT(rig.activities.followed, refreshed);
}

/// A task with a seek under way on a slow band.
// uses-cert: stamp GOLD E85F-683C-D192-4C36
struct SeekingTask : Rig {
    // uses-cert: stamp GOLD C4A1-8EBA-6F8A-BECB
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
    // uses-cert: stamp GOLD C4C2-BC68-A82B-E7E0
    [[nodiscard]] bool scanning() const
    {
        return radio.service.scanActivity() == radio::ScanActivity::Running;
    }

    /// Steps until the seek ends, at most kMostTurns times.
    // uses-cert: stamp GOLD 5581-D240-2674-610C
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

// uses-cert: stamp GOLD 9741-6C23-1AE5-5736
TEST(RadioTaskScan, givesTheScanItsTurnsUntilItEnds)
{
    SeekingTask rig;
    ASSERT_TRUE(rig.started);

    rig.stepToEnd();

    EXPECT_FALSE(rig.scanning());
    EXPECT_EQ(rig.radio.seams.scans.box.report().state,
              radio::ScanState::Done);
}

// uses-cert: stamp GOLD 07D8-CC9E-5C34-5049
TEST(RadioTaskScan, takesACommandBeforeTheNextTurn)
{
    SeekingTask rig;
    rig.task.step();

    EXPECT_TRUE(rig.call(command::CancelScan{}));

    EXPECT_FALSE(rig.scanning());
}

}  // namespace

/// The RDS a job read is published again after a command.
// uses-cert: stamp GOLD A838-01F2-ECBF-6DE0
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
    EXPECT_TRUE(rig.programmes.snapshot().station.programId.has_value());
}
