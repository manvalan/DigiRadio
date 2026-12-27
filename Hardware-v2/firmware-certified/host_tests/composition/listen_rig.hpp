// uses-cert: stamp-file GOLD FF4A-3A21-654E-7CEA
/// @file
/// The starter over the real dispatcher, analog control and gate, with the
/// playback memory and the restore that reads it.
#pragma once

#include <string>
#include <variant>
#include <vector>

#include "commands/command_dispatcher.hpp"
#include "../boot_core/fake_restart_pending.hpp"
#include "composition/listen_starter.hpp"
#include "composition/listen_stopper.hpp"
#include "compose/standby_ledger.hpp"
#include "cutoff_fakes.hpp"
#include "fake_analog_preference.hpp"
#include "fake_key_value_store.hpp"
#include "fake_millis_clock.hpp"
#include "fake_resume_board.hpp"
#include "gate_rig.hpp"
#include "../sound_hold_fake.hpp"
#include "platform/board_constants.hpp"
#include "power/analog_control.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/playback_resume.hpp"
#include "svc/resume_ramp.hpp"
#include "svc/sleep_desk.hpp"
#include "svc/speaker_listening.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace listen_test {

/// When the listening commands of these tests arrive.
inline constexpr core::Instant<core::ms> kAsked{
    core::Delay<core::ms>{0}};
/// When the domain asked at kAsked has settled.
inline constexpr core::Instant<core::ms> kSettled =
    kAsked + platform::kAnalogSettle;

/// The real analog control, counting the power-ons asked of it.
// uses-cert: stamp GOLD 6D2B-177F-3B6F-D91C
class CountingControl final : public power::IAnalogControl {
public:
    /// The control must outlive this.
    // uses-cert: stamp GOLD 20EA-D5AA-902A-3832
    explicit CountingControl(power::IAnalogControl& control) noexcept
        : control_{control}
    {
    }

    /// Counts and passes on.
    // uses-cert: stamp GOLD F048-CCBF-A6A3-F225
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> now) override
    {
        ++ons;
        return control_.turnOn(command, now);
    }

    /// Where each switch-off is noted, when the test watches.
    std::vector<std::string>* log{nullptr};
    /// Whether the switch-off fails, the supplies staying up.
    bool broken{false};

    /// Notes and passes on.
    // uses-cert: stamp GOLD A775-4003-29D7-4AAC
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        if (log != nullptr) {
            log->emplace_back("off");
        }
        if (broken) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        return control_.turnOff(command);
    }

    /// Passes on.
    // uses-cert: stamp GOLD CDE3-0DFC-9B25-98A0
    [[nodiscard]] power::AnalogStatus state(
        core::Instant<core::ms> now) const override
    {
        ++reads;
        return control_.state(now);
    }

    /// Power-ons asked.
    int ons{0};
    /// Reads of the domain asked.
    mutable int reads{0};

private:
    power::IAnalogControl& control_;
};

/// The analog domain with what may refuse it.
// uses-cert: stamp GOLD ABD9-A9CF-32C4-F382
struct Domain {
    /// Builds it over the preference, with the charger start-up outcome.
    // uses-cert: stamp GOLD 99F9-DB08-AFB0-8AAE
    Domain(const power::IAnalogPreference& preference,
           power::ChargeSafety charge) noexcept
        : control{power.gate, charge,
                  power::PresetSources{preference, latch, battery}}
    {
    }

    platform_test::FakePowerDomain power;
    power::BootPresetLatch latch;
    power::BatteryLatch battery;
    power::AnalogControl control;
};

/// What the resume reads and the starter writes.
// uses-cert: stamp GOLD 36E4-00F4-0DF4-7F2C
struct Memory {
    station_test::FakeKeyValueStore store;
    svc_shell::LockedPlaybackMemory playback{store};
    svc_test::FakeMillisClock clock;
    svc::LastStationMemory last{playback, clock};

    /// The station the resume would tune; nothing when none is kept.
    // uses-cert: stamp GOLD 42CD-6E8D-16A8-4A62
    [[nodiscard]] std::optional<svc::TuneTarget> station() const
    {
        return playback.current().lastStation();
    }
};

/// The standby of the output, noting what it is asked.
// uses-cert: stamp GOLD 4D2B-D25D-08AD-5341
class NotedOutput final : public svc::IStandby {
public:
    /// The calls, in order.
    // uses-cert: stamp GOLD B5EC-A383-7F62-8374
    explicit NotedOutput(std::vector<std::string>& log) noexcept : log_{log}
    {
    }

    /// Notes a mute; fails when told to.
    // uses-cert: stamp GOLD 0937-E0D3-7800-C490
    [[nodiscard]] std::expected<void, svc::SourceError> enter() override
    {
        log_.emplace_back("mute");
        if (broken) {
            return std::unexpected(svc::SourceError::MuteFailed);
        }
        return {};
    }

    /// Notes an unmute; refuses it, as the gate of the chip does, while the
    /// hold of the standby it is told to watch is taken.
    // uses-cert: stamp GOLD EB17-7A18-DB10-A8D7
    [[nodiscard]] std::expected<void, svc::SourceError> leave() override
    {
        if (gate != nullptr && gate->held) {
            return std::unexpected(svc::SourceError::HeldStandby);
        }
        log_.emplace_back("unmute");
        return {};
    }

    /// Whether the mute fails.
    bool broken{false};
    /// The hold of the standby the unmute waits for; none by default.
    const hold_test::FakeSoundHold* gate{nullptr};

private:
    std::vector<std::string>& log_;
};

/// The supply of the analog domain as the standby record asks it.
// uses-cert: stamp GOLD 59D2-88CA-A068-0F6E
class DomainCycle final : public svc::IAnalogCycle {
public:
    /// The control must outlive this.
    // uses-cert: stamp GOLD 6382-B1E9-D929-A38A
    explicit DomainCycle(const power::IAnalogControl& control) noexcept
        : control_{control}
    {
    }

    /// Whether the domain is powered.
    // uses-cert: stamp GOLD 16E2-0482-9FA7-1897
    [[nodiscard]] bool analogOn() const override
    {
        return control_.state(kSettled).state != power::AnalogState::Off;
    }

    /// One power-on is enough for these tests.
    // uses-cert: stamp GOLD 7ADA-89D7-489B-92BA
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

private:
    const power::IAnalogControl& control_;
};

/// A speaker state the test sets.
// uses-cert: stamp GOLD 0056-4717-11E5-816A
class SetSpeaker final : public svc::ISpeakerListening {
public:
    /// What it says.
    svc::SpeakerListening said{svc::SpeakerListening::NoSpeaker};

    // uses-cert: stamp GOLD 1E78-CFAF-B8C9-9130
    [[nodiscard]] svc::SpeakerListening state() const override
    {
        return said;
    }

    // uses-cert: stamp GOLD 6DBC-B536-70BC-5F00
    [[nodiscard]] std::optional<core::Instant<core::ms>> since()
        const override
    {
        return std::nullopt;
    }
};

/// The analog supply as the sleep asks it.
// uses-cert: stamp GOLD 3135-123F-352A-55D6
class DomainStatus final : public svc::IAnalogStatus {
public:
    // uses-cert: stamp GOLD D743-5EF6-BB33-8A03
    explicit DomainStatus(const power::IAnalogControl& control) noexcept
        : control_{control}
    {
    }

    // uses-cert: stamp GOLD 8C82-DF93-84D7-865C
    [[nodiscard]] bool analogOn() const override
    {
        return control_.state(kSettled).state != power::AnalogState::Off;
    }

    // uses-cert: stamp GOLD D469-4B51-000A-4372
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

private:
    const power::IAnalogControl& control_;
};

/// The analog domain, the preference and the memory of the station.
// uses-cert: stamp GOLD 427B-C99D-7EF2-E9D8
struct RadioParts {
    /// The charger start-up outcome decides what may refuse.
    // uses-cert: stamp GOLD 4425-3889-CC48-C163
    explicit RadioParts(power::ChargeSafety charge) noexcept
        : domain{preference, charge}
    {
    }

    /// The stored preference.
    power_test::FakeAnalogPreference preference;
    /// The real dispatcher over it.
    commands::CommandDispatcher dispatcher{preference};
    /// The analog domain.
    Domain domain;
    /// The control, counted.
    CountingControl control{domain.control};
    /// The playback memory.
    Memory memory;
    /// The pending restart the gate and the starter ask.
    fakes::FakeRestartPending& restart{domain.power.restart};
};

/// The output standby over the domain.
// uses-cert: stamp GOLD 2622-4A58-20D6-E393
struct OutputParts : RadioParts {
    using RadioParts::RadioParts;

    /// The mutes and switch-offs, in order.
    std::vector<std::string> log{};
    /// The hold of the stop.
    hold_test::FakeSoundHold held;
    /// The standby of the selector.
    NotedOutput output{log};
    /// The supply as the record asks it.
    DomainCycle cycle{domain.control};
    /// The standby every actor uses.
    compose::StandbyLedger ledger{output, cycle};
    /// The supply as the sleep asks it.
    DomainStatus status{domain.control};
    /// What is asked of the sleep timer.
    svc::SleepDesk desk{status};
};

/// The starter over its real parts.
// uses-cert: stamp GOLD DA8C-2466-04C9-B513
struct ListenRig : OutputParts {
    /// A charger start-up that worked, unless told otherwise.
    // uses-cert: stamp GOLD F07B-F592-09DF-FBE2
    explicit ListenRig(power::ChargeSafety charge = power::ChargeSafety::
                           fromBoot(power::StartupReport{})) noexcept
        : OutputParts{charge}
    {
    }

    /// The hold of the standby.
    hold_test::FakeSoundHold asleep;
    /// The ordered switch-off.
    composition::QuietSequence quiet{
        {ledger, dispatcher, control, held, asleep}};
    /// The switch-on by listening.
    composition::ListenStarter starter{composition::ListenPorts{
        dispatcher, control, memory.last, preference, quiet,
        restart, domain.battery}};
    /// The stop of a person.
    composition::ListenStopper stopper{
        {starter, quiet, dispatcher, control, desk}};

    /// A listening command over HTTP at kAsked.
    // uses-cert: stamp GOLD F4A4-832A-40E0-CE0A
    auto play(const svc::TuneTarget& target)
    {
        return starter.start(target, commands::Channel::Http, kAsked);
    }

    /// Whether the preference stored is On.
    // uses-cert: stamp GOLD 3193-45A3-C400-B5C0
    [[nodiscard]] bool listening() const
    {
        return preference.value == power::AutoPreference::On;
    }
};

}  // namespace listen_test
