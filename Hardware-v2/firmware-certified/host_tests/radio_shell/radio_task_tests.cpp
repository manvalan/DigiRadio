// uses-cert: stamp-file GOLD 49FA-5CD5-2296-2B25
/// @file
/// Host tests of the loop of the radio task, without FreeRTOS.

#include <functional>
#include <utility>

#include <gtest/gtest.h>

#include "mailbox_test_constants.hpp"
#include "radio_shell/radio_task.hpp"
#include "radio_shell/task_period_constants.hpp"
#include "service_rig.hpp"

namespace {

using radio_shell::kRefreshPeriod;
namespace command = radio::command;

/// A wait for work lets the time of the bench pass, after running once what
/// the test hooked in; a wait for a reply runs the hook too.
// uses-cert: stamp GOLD CB0C-1D32-BE7B-F8E9
class BenchSignals final : public radio_shell::IRadioSignals {
public:
    // uses-cert: stamp GOLD 0FCB-538D-C18D-AAFA
    explicit BenchSignals(radio_test::FakeRadioTime& time) noexcept
        : time_(time)
    {
    }

    // uses-cert: stamp GOLD 0694-DCFB-B8EA-5B52
    void raiseWork() override {}

    // uses-cert: stamp GOLD AC48-8A95-6F9A-1B82
    void waitWork(radio::WaitMs most) override { pass(most); }

    // uses-cert: stamp GOLD 7C7B-A056-4E22-5CA4
    void raiseReply(radio_shell::ReplySlot) override {}

    // uses-cert: stamp GOLD 9E4C-FFCB-26BA-79A9
    void waitReply(radio_shell::ReplySlot, radio::WaitMs most) override
    {
        pass(most);
    }

    std::function<void()> duringWait;

private:
    // uses-cert: stamp GOLD 3623-6ED0-1217-42F9
    void pass(radio::WaitMs most)
    {
        if (auto hook = std::exchange(duringWait, {})) {
            hook();
            return;
        }
        time_.waitMs(most.count);
    }

    radio_test::FakeRadioTime& time_;
};

/// The task over a service on the bench.
// uses-cert: stamp GOLD CA8B-8219-D894-F5FF
struct Rig {
    radio_test::ServiceRig radio;
    BenchSignals signals{radio.bench.time};
    radio_shell::RadioMailbox mailbox{signals, radio.bench.time};
    radio::ServiceListBox lists;
    radio_shell::RadioTask task{
        {radio.service, mailbox, lists, radio.bench.time}};

    /// Submits, with the task stepping while the caller waits: twice at
    /// most, as the first turn may be a refresh.
    // uses-cert: stamp GOLD F43C-D7F7-61CD-BBAD
    [[nodiscard]] bool call(const radio::RadioCommand& command)
    {
        signals.duringWait = [this] {
            task.step();
            signals.duringWait = [this] { task.step(); };
        };
        const radio::Deadline deadline{
            radio.bench.time.nowMs() + radio_shell_test::kLaterMs};
        const auto reply = mailbox.submit(command, deadline);
        signals.duringWait = {};
        return reply.has_value() && reply->outcome.has_value();
    }
};

/// Runs while the clock is below the limit.
// uses-cert: stamp GOLD 1277-58A8-14EE-0A9C
class Until final : public boot::IRunCondition {
public:
    // uses-cert: stamp GOLD B332-E689-C0F4-9E84
    Until(const radio::IClockMs& clock, std::uint64_t limit) noexcept
        : clock_(clock), limit_(limit)
    {
    }

    // uses-cert: stamp GOLD 9A75-3EE1-F326-7909
    [[nodiscard]] bool keepRunning() const override
    {
        return clock_.nowMs() < limit_;
    }

private:
    const radio::IClockMs& clock_;
    std::uint64_t limit_;
};

// uses-cert: stamp GOLD 2E5B-2839-431A-CBF9
TEST(RadioTask, RefreshesOncePerPeriod)
{
    Rig rig;
    rig.task.step();
    const std::size_t first = rig.radio.seams.alive.beats;
    rig.task.step();
    EXPECT_EQ(rig.radio.bench.time.nowMs(), kRefreshPeriod.count);
    EXPECT_EQ(rig.radio.seams.alive.beats, first);
    rig.task.step();
    EXPECT_EQ(rig.radio.seams.alive.beats, first + 1);
}

// uses-cert: stamp GOLD E920-DD29-C2DD-EA8B
TEST(RadioTask, RefreshesUnderAStreamOfCommands)
{
    Rig rig;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    ASSERT_TRUE(rig.call(command::StopService{}));
    rig.radio.bench.time.waitMs(kRefreshPeriod.count);
    rig.radio.bench.journal.clear();
    rig.task.step();
    const std::vector<std::uint32_t> refresh = {radio_test::kSeenFmRsq};
    EXPECT_EQ(rig.radio.opcodes(), refresh);
}

// uses-cert: stamp GOLD E6EB-8F63-7131-C714
TEST(RadioTask, PublishesTheListBeforeTheReplyAndWithdrawsIt)
{
    Rig rig;
    const auto channel =
        *radio::DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Dab}));
    ASSERT_TRUE(rig.call(command::TuneDab{channel}));
    EXPECT_FALSE(rig.lists.catalog().has_value());
    rig.radio.chip.replies().announceList();
    rig.radio.bench.time.waitMs(kRefreshPeriod.count);
    rig.task.step();
    ASSERT_TRUE(rig.lists.catalog().has_value());
    ASSERT_TRUE(rig.call(command::TuneDab{channel}));
    EXPECT_FALSE(rig.lists.catalog().has_value());
}

// uses-cert: stamp GOLD 072C-BF3A-69C7-FF20
TEST(RadioTask, RunsWhileToldTo)
{
    Rig rig;
    const Until until{rig.radio.bench.time,
                      kRefreshPeriod.count + kRefreshPeriod.count};
    rig.task.run(until);
    EXPECT_GE(rig.radio.bench.time.nowMs(), kRefreshPeriod.count);
}

/// With the analog side off the periodic refresh drives neither RSTB nor
/// the bus.
// uses-cert: stamp GOLD C204-E5BB-73E8-98AF
TEST(RadioTask, RefreshWithTheAnalogSideOffTouchesNothing)
{
    Rig rig;
    ASSERT_TRUE(rig.call(command::Boot{radio::Band::Fm}));
    rig.radio.seams.analog.on = false;
    const std::size_t transfers = rig.radio.chip.transfers();
    rig.radio.bench.journal.clear();
    rig.radio.bench.time.waitMs(kRefreshPeriod.count);
    rig.task.step();
    rig.radio.bench.time.waitMs(kRefreshPeriod.count);
    rig.task.step();
    EXPECT_EQ(rig.radio.chip.transfers(), transfers);
    for (const auto& event : rig.radio.bench.journal) {
        EXPECT_NE(event.step, radio_test::Step::Rstb);
    }
}

}  // namespace
