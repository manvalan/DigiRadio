// uses-cert: stamp-file GOLD 460C-F273-32E7-52D1
/// @file
/// The alarm runner over the fakes of its ports and the real stores.
#pragma once

#include <expected>
#include <utility>
#include <vector>

#include "alarm_runner_test_constants.hpp"
#include "alarm_wake_rig.hpp"
#include "fake_key_value_store.hpp"
#include "svc/alarm_runner.hpp"
#include "svc/alarm_store.hpp"

namespace alarm_test {

/// A local clock the test sets.
// uses-cert: stamp GOLD B4EC-4675-076A-3204
class FakeLocalClock final : public svc::ILocalClock {
public:
    /// The minute it reads.
    svc::LocalMinute at{core::Delay<svc::minute>{kWakeMinute}};
    /// Whether it has no time.
    bool synced{true};

    /// As set.
    // uses-cert: stamp GOLD BFB4-9061-2706-B6BC
    std::expected<svc::LocalStamp, svc::ClockError> now() const override
    {
        if (!synced) {
            return std::unexpected(svc::ClockError::NotSynced);
        }
        return svc::localStampOf(at);
    }
};

/// A sleep that keeps what it is asked.
// uses-cert: stamp GOLD AA90-2282-3207-7CBC
class FakeSleepControl final : public svc::ISleepControl {
public:
    std::vector<svc::SleepRequest> asked;

    /// Keeps the request.
    // uses-cert: stamp GOLD 353C-296E-15F1-4C1F
    std::expected<void, svc::SleepRequestError> request(
        const svc::SleepRequest& wanted) override
    {
        asked.push_back(wanted);
        return {};
    }

    /// Idle.
    // uses-cert: stamp GOLD 19F2-0042-E282-182A
    svc::SleepStatus status() const override { return {}; }
};

/// An outcome written for an alarm.
using Written = std::vector<std::pair<std::uint32_t, svc::AlarmOutcome>>;

/// The runner under test, with the station of its alarms stored.
// uses-cert: stamp GOLD BC8D-4043-AC06-B16C
struct RunnerRig : WakeFakes {
    FakeLocalClock clock;
    FakeSleepControl sleep;
    station_test::FakeKeyValueStore saved;
    svc::AlarmStore store{saved};
    svc::AlarmRunner runner{{clock, store, sleep,
                             {{supply, sound},
                              {output, output, output, output, output},
                              {radio, radio, stations},
                              journal}}};
    core::Instant<core::ms> time = kWakeNow;

    /// Stores the station of the alarms.
    // uses-cert: stamp GOLD 79B5-F240-4685-1052
    RunnerRig()
    {
        stations.stations.push_back(*svc::Station::fm(
            kWakeFmKhz, *svc::StationName::make("wake")));
    }

    /// The radio is off: an alarm has to power it on.
    // uses-cert: stamp GOLD CF39-FD83-591C-C0C5
    void switchedOff()
    {
        supply.power = svc::WakeSupplyState::Off;
        sound.held.insert(svc::WakeHold::Standby);
    }

    /// Adds an alarm at that minute of the hour of the tests.
    // uses-cert: stamp GOLD AD29-10A1-3383-24AA
    void add(svc::AlarmAction action, int minute,
             core::Delay<svc::minute> duration = kStaysOn)
    {
        svc::AlarmSpec spec;
        spec.action = action;
        spec.time = *svc::AlarmTime::make(kAlarmHour, minute, kEveryDay);
        spec.station = kWakeFmKhz;
        spec.sound.duration = *svc::AlarmDuration::make(duration);
        spec.sound.fadeIn = *svc::FadeIn::make(kRunnerFade);
        static_cast<void>(store.load());
        static_cast<void>(store.add(*svc::Alarm::create(spec)));
    }

    /// One round after one period.
    // uses-cert: stamp GOLD A7D8-4ACF-951D-E827
    void tick()
    {
        time = time + kRound;
        runner.tick(time);
    }

    /// Enough rounds for any sequence without waits.
    // uses-cert: stamp GOLD A9E2-0AC5-EDD5-6997
    void ticks()
    {
        for (int done = 0; done < kEnoughRounds; ++done) {
            tick();
        }
    }

    /// Rounds after letting that time pass.
    // uses-cert: stamp GOLD 301B-37AB-BC57-1334
    void after(core::Delay<core::ms> passed)
    {
        time = time + passed;
        ticks();
    }

    /// Rounds with the local clock that much further.
    // uses-cert: stamp GOLD D63F-B072-F1FC-6563
    void later(core::Delay<svc::minute> step)
    {
        clock.at = clock.at + step;
        ticks();
    }

    /// Every outcome written, oldest first.
    // uses-cert: stamp GOLD 7BF6-FAD9-0B8A-88C4
    Written written() const
    {
        Written all;
        for (const auto& entry : journal.written) {
            all.emplace_back(entry.id.value(), entry.outcome);
        }
        return all;
    }
};

}  // namespace alarm_test
