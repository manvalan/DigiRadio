// uses-cert: stamp-file GOLD 1AE4-A6B5-1D16-FAB3
/// @file
/// The wake sequence over the fakes of its ports.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "../net_api/fake_station_store.hpp"
#include "fake_wake_ports.hpp"
#include "svc/alarm_journal_port.hpp"
#include "svc/alarm_wake_sequence.hpp"

namespace alarm_test {

/// Journal that keeps every write, so that a test can count them.
// uses-cert: stamp GOLD 28A5-29C4-39EA-A39C
class FakeWakeJournal final : public svc::IAlarmJournal {
public:
    /// Every write, oldest first.
    std::vector<svc::JournalEntry> written;

    /// Nothing is saved.
    // uses-cert: stamp GOLD D415-63EF-4911-12B2
    std::expected<void, svc::AlarmStoreError> load() override { return {}; }

    /// The entries written, as the journal keeps them.
    // uses-cert: stamp GOLD 5957-0490-B94F-6850
    const svc::AlarmJournal& journal() const override { return kept_; }

    /// Keeps the entry.
    // uses-cert: stamp GOLD E58D-B54F-DBAB-6A4D
    std::expected<void, svc::AlarmStoreError> record(
        const svc::JournalEntry& entry) override
    {
        written.push_back(entry);
        kept_.record(entry);
        return {};
    }

private:
    svc::AlarmJournal kept_;
};

/// The alarm due with that station, none meaning the beep.
// uses-cert: stamp GOLD 1CAA-3706-76F1-C76B
inline svc::DueAlarm dueAlarm(std::optional<svc::TuneTarget> station)
{
    svc::AlarmSpec spec;
    spec.station = station;
    return {{svc::AlarmId::fixed(kWakeAlarmId), *svc::Alarm::create(spec)},
            svc::LocalMinute{core::Delay<svc::minute>{kWakeMinute}}};
}

/// Every fake, sharing one log.
// uses-cert: stamp GOLD 706A-4E8F-CBE3-14C2
struct WakeFakes {
    /// The calls of every port.
    Calls log;
    /// The analog supply.
    FakeWakeSupply supply{log};
    /// What the DSP says.
    FakeWakeSound sound;
    /// Volume, wake, standby and resume ramp.
    FakeWakeOutput output{log, sound};
    /// Source and tuner.
    FakeWakeRadio radio{log};
    /// The saved stations.
    api_test::FakeStationStore stations;
    /// The writes of the outcomes.
    FakeWakeJournal journal;
};

/// The sequence under test, with the station of the alarm stored.
// uses-cert: stamp GOLD 5066-5895-2285-C929
struct WakeRig : WakeFakes {
    /// The sequence under test.
    svc::WakeSequence sequence{{{supply, sound},
                                {output, output, output, output, output},
                                {radio, radio, stations},
                                journal}};
    /// The time of the last round.
    core::Instant<core::ms> now = kWakeNow;
    /// What the last round answered.
    svc::WakeProgress seen{svc::WakeProgress::Idle};

    /// Stores the station of the alarm.
    // uses-cert: stamp GOLD A682-3071-058B-9243
    WakeRig()
    {
        stations.stations.push_back(*svc::Station::fm(
            kWakeFmKhz, *svc::StationName::make("wake")));
    }

    /// The radio is off: the alarm has to power it on.
    // uses-cert: stamp GOLD F06A-1DC9-04D5-180E
    void switchedOff()
    {
        supply.power = svc::WakeSupplyState::Off;
        sound.held.insert(svc::WakeHold::Standby);
    }

    /// Starts the alarm with its stored station.
    // uses-cert: stamp GOLD A4F5-F929-2C2A-34DF
    void begin() { sequence.begin(dueAlarm(kWakeFmKhz), now); }

    /// One round after one period.
    // uses-cert: stamp GOLD 2964-CB40-DA76-333C
    void round()
    {
        now = now + kRound;
        seen = sequence.advance(now);
    }

    /// That many rounds.
    // uses-cert: stamp GOLD 5798-84B0-8BC5-B60B
    void rounds(int count)
    {
        for (int done = 0; done < count; ++done) {
            round();
        }
    }

    /// Rounds after letting that time pass.
    // uses-cert: stamp GOLD 97DB-FCC6-CD1C-ACCF
    void after(core::Delay<core::ms> time)
    {
        now = now + time;
        rounds(kEnoughRounds);
    }

    /// The outcomes written, in order.
    // uses-cert: stamp GOLD 871C-B034-09CC-0F46
    std::vector<svc::AlarmOutcome> outcomes() const
    {
        std::vector<svc::AlarmOutcome> all;
        for (const auto& entry : journal.written) {
            all.push_back(entry.outcome);
        }
        return all;
    }
};

/// One outcome, as outcomes() gives it.
// uses-cert: stamp GOLD E99A-F8EF-B75E-A746
inline std::vector<svc::AlarmOutcome> only(svc::AlarmOutcome outcome)
{
    return {outcome};
}

}  // namespace alarm_test
