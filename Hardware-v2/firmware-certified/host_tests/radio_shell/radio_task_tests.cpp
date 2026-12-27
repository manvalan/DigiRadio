// uses-cert: stamp-file GOLD 457E-A9E4-50C0-0E5A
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
// uses-cert: stamp GOLD 28F7-19DD-CF12-DFEE
class BenchSignals final : public radio_shell::IRadioSignals {
public:
    // uses-cert: stamp GOLD 84B4-F27E-ADE9-15F3
    explicit BenchSignals(radio_test::FakeRadioTime& time) noexcept
        : time_(time)
    {
    }

    // uses-cert: stamp GOLD C9F1-1335-DBCF-2D58
    void raiseWork() override {}

    // uses-cert: stamp GOLD 27EB-B578-6447-FBF2
    void waitWork(core::Delay<core::ms> most) override { pass(most); }

    // uses-cert: stamp GOLD 2AC7-0D6D-597C-D252
    void raiseReply(radio_shell::ReplySlot) override {}

    // uses-cert: stamp GOLD B6AD-0796-D59F-4E65
    void waitReply(radio_shell::ReplySlot, core::Delay<core::ms> most) override
    {
        pass(most);
    }

    std::function<void()> duringWait;

private:
    // uses-cert: stamp GOLD 3D4F-FAF5-C6AC-DF4E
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
// uses-cert: stamp GOLD 24AE-5F3C-9EA7-DA74
class FakeActivities final : public radio::IRadioActivities {
public:
    // uses-cert: stamp GOLD 4900-28AB-2CFF-5F96
    explicit FakeActivities(const core::IMonotonicClock& clock) noexcept
        : clock_(clock)
    {
    }

    // uses-cert: stamp GOLD BAD5-9FE0-A11B-AD5C
    void afterCommand(radio::RadioService&) override { ++followed; }

    // uses-cert: stamp GOLD 2A7D-161D-3DEA-9E14
    void runDue(radio::RadioService&) override { ++runs; }

    // uses-cert: stamp GOLD 44ED-9FB2-AA56-970C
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

/// The counters of a slideshow in the PSRAM and the box they are
/// published into.
// uses-cert: stamp GOLD 8F5B-96DE-ABBE-EF58
struct SlideRig {
    radio::SlideCounters counters;
    radio::SlideHealthBox box;
    radio::SlideHealthFeed feed{counters, radio::SlideMemoryState::Psram,
                                box};
};

/// Where the task publishes.
// uses-cert: stamp GOLD E292-C425-4BBF-27FE
struct Published {
    radio::ServiceListBox lists;
    radio::RdsBox programmes;
    SlideRig slides;
};

/// The task over a service on the bench.
// uses-cert: stamp GOLD 003A-B010-DA9C-8CA9
struct Rig {
    radio_test::ServiceRig radio;
    BenchSignals signals{radio.bench.time};
    radio_shell::RadioMailbox mailbox{signals, radio.bench.time};
    FakeActivities activities{radio.bench.time};
    Published out;
    radio_shell::RadioTask task{{radio.service, mailbox, out.lists,
                                 radio.bench.time, activities,
                                 out.programmes, out.slides.feed}};

    /// Submits, with the task stepping while the caller waits: twice at
    /// most, as the first turn may be a refresh.
    // uses-cert: stamp GOLD B2F0-DC7D-132E-54C9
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

// uses-cert: stamp GOLD 91ED-48A3-B149-4509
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

// uses-cert: stamp GOLD EDE3-B88B-5318-AAFB
TEST(RadioTask, PublishesTheListBeforeTheReplyAndWithdrawsIt)
{
    Rig rig;
    const auto channel =
        *radio::DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.call(command::TuneDab{channel}));
    EXPECT_FALSE(rig.out.lists.catalog().has_value());
    rig.radio.chip.replies().announceList();
    rig.radio.bench.time.wait(kRefreshPeriod);
    rig.task.step();
    ASSERT_TRUE(rig.out.lists.catalog().has_value());
    ASSERT_TRUE(rig.call(command::TuneDab{channel}));
    EXPECT_FALSE(rig.out.lists.catalog().has_value());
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
// uses-cert: stamp GOLD BD0A-6031-54EE-61F2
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
    EXPECT_TRUE(rig.out.programmes.snapshot().station.programId.has_value());
}

/// The counters of the slideshow reach the box after a command.
// uses-cert: stamp GOLD B047-27F9-FC4C-11E2
TEST(RadioTask, PublishesTheSlidesAfterACommand)
{
    Rig rig;
    rig.out.slides.counters.completed = radio_shell_test::kShownSlides;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    const radio::SlideHealth published = rig.out.slides.box.slides();
    EXPECT_EQ(published.memory, radio::SlideMemoryState::Psram);
    EXPECT_EQ(published.counters.completed, radio_shell_test::kShownSlides);
}

/// A periodic job fills the counters: they reach the box after it.
// uses-cert: stamp GOLD 3FA4-1362-6027-413B
TEST(RadioTask, PublishesTheSlidesAfterAJob)
{
    Rig rig;
    rig.task.step();
    rig.out.slides.counters.discarded = radio_shell_test::kDroppedGroups;
    rig.activities.alwaysDue = true;
    rig.task.step();
    ASSERT_GT(rig.activities.runs, 0);
    EXPECT_EQ(rig.out.slides.box.slides().counters.discarded,
              radio_shell_test::kDroppedGroups);
}
