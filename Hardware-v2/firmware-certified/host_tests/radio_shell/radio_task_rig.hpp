// uses-cert: stamp-file GOLD 8439-65D8-51C3-F889
/// @file
/// The radio task over a service on the bench, without FreeRTOS.
#pragma once

#include <functional>
#include <utility>

#include "mailbox_test_constants.hpp"
#include "radio/tune_stamp_box.hpp"
#include "radio_shell/radio_task.hpp"
#include "radio_shell/task_period_constants.hpp"
#include "service_rig.hpp"

namespace radio_shell_test {

/// A wait for work lets the time of the bench pass, after running once what
/// the test hooked in; a wait for a reply runs the hook too.
// uses-cert: stamp GOLD 9767-E8BB-62B8-7799
class BenchSignals final : public radio_shell::IRadioSignals {
public:
    // uses-cert: stamp GOLD 26FB-2363-2FED-BE85
    explicit BenchSignals(radio_test::FakeRadioTime& time) noexcept
        : time_(time)
    {
    }

    // uses-cert: stamp GOLD 511D-EFF4-7DD2-34B4
    void raiseWork() override {}

    // uses-cert: stamp GOLD 91DF-FDB6-4DB5-88FE
    void waitWork(core::Delay<core::ms> most) override { pass(most); }

    // uses-cert: stamp GOLD 0E5D-3CFE-6238-2E20
    void raiseReply(radio_shell::ReplySlot) override {}

    // uses-cert: stamp GOLD 9359-345F-E686-1D2D
    void waitReply(radio_shell::ReplySlot, core::Delay<core::ms> most) override
    {
        pass(most);
    }

    std::function<void()> duringWait;

private:
    // uses-cert: stamp GOLD 8D6B-746D-95D9-6133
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
// uses-cert: stamp GOLD 7BB0-B619-7715-6B5F
class FakeActivities final : public radio::IRadioActivities {
public:
    // uses-cert: stamp GOLD 90BD-C7A8-1AE1-4CA2
    explicit FakeActivities(const core::IMonotonicClock& clock) noexcept
        : clock_(clock)
    {
    }

    // uses-cert: stamp GOLD E109-E2F5-B951-C4C1
    void afterCommand(radio::RadioService&) override { ++followed; }

    // uses-cert: stamp GOLD D135-8663-B1CB-5136
    void runDue(radio::RadioService&) override { ++runs; }

    // uses-cert: stamp GOLD 7A5C-75B8-A561-751E
    [[nodiscard]] core::Instant<core::ms> nextDue() const override
    {
        const core::Delay<core::ms> later =
            radio_shell::kRefreshPeriod + radio_shell::kRefreshPeriod;
        return alwaysDue ? clock_.now() : clock_.now() + later;
    }

    bool alwaysDue{false};
    int runs{0};
    int followed{0};

private:
    const core::IMonotonicClock& clock_;
};

/// What the task publishes after a command.
// uses-cert: stamp GOLD 20CC-DDDD-C6CA-51E1
struct TaskBoxes {
    /// The tunes are stamped with this clock.
    // uses-cert: stamp GOLD 8B4B-7783-1A2F-7F73
    explicit TaskBoxes(const core::IMonotonicClock& clock) : tunes(clock) {}

    /// The DAB services.
    radio::ServiceListBox lists;
    /// The RDS.
    radio::RdsBox programmes;
    /// The last tune that worked.
    radio::TuneStampBox tunes;
};

/// The task over a service on the bench.
// uses-cert: stamp GOLD 4EB5-8277-491F-E165
struct Rig {
    radio_test::ServiceRig radio;
    BenchSignals signals{radio.bench.time};
    radio_shell::RadioMailbox mailbox{signals, radio.bench.time};
    TaskBoxes boxes{radio.bench.time};
    FakeActivities activities{radio.bench.time};
    radio_shell::RadioTask task{{radio.service, mailbox, boxes.lists,
                                 radio.bench.time, activities,
                                 boxes.programmes, boxes.tunes}};

    /// Submits, with the task stepping while the caller waits: twice at
    /// most, as the first turn may be a refresh.
    // uses-cert: stamp GOLD CB48-A6CE-F13D-919C
    [[nodiscard]] bool call(const radio::RadioCommand& command)
    {
        signals.duringWait = [this] {
            task.step();
            signals.duringWait = [this] { task.step(); };
        };
        const core::Instant<core::ms> deadline =
            radio.bench.time.now() +
            core::Delay<core::ms>{kLaterMs};
        const auto reply = mailbox.submit(command, deadline);
        signals.duringWait = {};
        return reply.has_value() && reply->outcome.has_value();
    }
};

}  // namespace radio_shell_test
