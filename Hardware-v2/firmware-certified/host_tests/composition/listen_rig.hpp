// uses-cert: stamp-file GOLD 8AFC-D0C9-1831-EA55
/// @file
/// The starter over the real dispatcher, analog control and gate, with the
/// playback memory and the restore that reads it.
#pragma once

#include <string>
#include <variant>
#include <vector>

#include "commands/command_dispatcher.hpp"
#include "composition/listen_starter.hpp"
#include "composition/listen_stopper.hpp"
#include "compose/standby_ledger.hpp"
#include "cutoff_fakes.hpp"
#include "fake_analog_preference.hpp"
#include "fake_key_value_store.hpp"
#include "fake_millis_clock.hpp"
#include "fake_resume_board.hpp"
#include "gate_rig.hpp"
#include "platform/board_constants.hpp"
#include "power/analog_control.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/playback_resume.hpp"
#include "svc/resume_ramp.hpp"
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
// uses-cert: stamp GOLD 4D7D-43DA-B153-AD81
class CountingControl final : public power::IAnalogControl {
public:
    /// The control must outlive this.
    // uses-cert: stamp GOLD AD2E-FC38-0B84-ABBF
    explicit CountingControl(power::IAnalogControl& control) noexcept
        : control_{control}
    {
    }

    /// Counts and passes on.
    // uses-cert: stamp GOLD 9FB4-7423-222F-D5E6
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> now) override
    {
        ++ons;
        return control_.turnOn(command, now);
    }

    /// Where each switch-off is noted, when the test watches.
    std::vector<std::string>* log{nullptr};

    /// Notes and passes on.
    // uses-cert: stamp GOLD 6AD5-26D7-8F48-C9F9
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        if (log != nullptr) {
            log->emplace_back("off");
        }
        return control_.turnOff(command);
    }

    /// Passes on.
    // uses-cert: stamp GOLD AB19-9F13-67C6-6820
    [[nodiscard]] power::AnalogStatus state(
        core::Instant<core::ms> now) const override
    {
        return control_.state(now);
    }

    /// Power-ons asked.
    int ons{0};

private:
    power::IAnalogControl& control_;
};

/// The analog domain with what may refuse it.
// uses-cert: stamp GOLD BEAB-5D44-4BD6-587C
struct Domain {
    /// Builds it over the preference, with the charger start-up outcome.
    // uses-cert: stamp GOLD DA10-5C0A-BD44-C71C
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
// uses-cert: stamp GOLD 91F8-DEB5-5E40-1DC4
struct Memory {
    station_test::FakeKeyValueStore store;
    svc_shell::LockedPlaybackMemory playback{store};
    svc_test::FakeMillisClock clock;
    svc::LastStationMemory last{playback, clock};

    /// The station the resume would tune; nothing when none is kept.
    // uses-cert: stamp GOLD 9079-396B-80B8-4A76
    [[nodiscard]] std::optional<svc::TuneTarget> station() const
    {
        return playback.current().lastStation();
    }
};

/// The standby of the output, noting what it is asked.
// uses-cert: stamp GOLD 893C-6F0A-9F70-F10B
class NotedOutput final : public svc::IStandby {
public:
    /// The calls, in order.
    // uses-cert: stamp GOLD 48C1-D4D1-47E2-0D5B
    explicit NotedOutput(std::vector<std::string>& log) noexcept : log_{log}
    {
    }

    /// Notes a mute; fails when told to.
    // uses-cert: stamp GOLD 86C0-0133-2A9E-7598
    [[nodiscard]] std::expected<void, svc::SourceError> enter() override
    {
        log_.emplace_back("mute");
        if (broken) {
            return std::unexpected(svc::SourceError::MuteFailed);
        }
        return {};
    }

    /// Notes an unmute.
    // uses-cert: stamp GOLD 63BB-8E40-0763-EBFC
    [[nodiscard]] std::expected<void, svc::SourceError> leave() override
    {
        log_.emplace_back("unmute");
        return {};
    }

    /// Whether the mute fails.
    bool broken{false};

private:
    std::vector<std::string>& log_;
};

/// The supply of the analog domain as the standby record asks it.
// uses-cert: stamp GOLD 6006-DA6A-EF99-8309
class DomainCycle final : public svc::IAnalogCycle {
public:
    /// The control must outlive this.
    // uses-cert: stamp GOLD 25D4-1246-93FA-A15E
    explicit DomainCycle(const power::IAnalogControl& control) noexcept
        : control_{control}
    {
    }

    /// Whether the domain is powered.
    // uses-cert: stamp GOLD 884B-6368-0F47-78DE
    [[nodiscard]] bool analogOn() const override
    {
        return control_.state(kSettled).state != power::AnalogState::Off;
    }

    /// One power-on is enough for these tests.
    // uses-cert: stamp GOLD 6578-613E-3ADB-7B4C
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

private:
    const power::IAnalogControl& control_;
};

/// A speaker state the test sets.
// uses-cert: stamp GOLD 5FF7-2CDB-2266-7139
class SetSpeaker final : public svc::ISpeakerListening {
public:
    /// What it says.
    svc::SpeakerListening said{svc::SpeakerListening::NoSpeaker};

    // uses-cert: stamp GOLD 41A2-F6B1-1FD1-0BDC
    [[nodiscard]] svc::SpeakerListening state() const override
    {
        return said;
    }

    // uses-cert: stamp GOLD 4977-0FDD-21F2-5E39
    [[nodiscard]] std::optional<core::Instant<core::ms>> since()
        const override
    {
        return std::nullopt;
    }
};

/// The analog domain, the preference and the memory of the station.
// uses-cert: stamp GOLD E4FC-2F95-3693-318D
struct RadioParts {
    /// The charger start-up outcome decides what may refuse.
    // uses-cert: stamp GOLD ADFE-F182-62AD-61D8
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
};

/// The output standby over the domain.
// uses-cert: stamp GOLD 6BAB-D3A7-32A5-13B4
struct OutputParts : RadioParts {
    using RadioParts::RadioParts;

    /// The mutes and switch-offs, in order.
    std::vector<std::string> log{};
    /// The standby of the selector.
    NotedOutput output{log};
    /// The supply as the record asks it.
    DomainCycle cycle{domain.control};
    /// The standby every actor uses.
    compose::StandbyLedger ledger{output, cycle};
};

/// The starter over its real parts.
// uses-cert: stamp GOLD EBF2-7E9F-05CC-761F
struct ListenRig : OutputParts {
    /// A charger start-up that worked, unless told otherwise.
    // uses-cert: stamp GOLD 84A6-9BAC-3945-0408
    explicit ListenRig(power::ChargeSafety charge = power::ChargeSafety::
                           fromBoot(power::StartupReport{})) noexcept
        : OutputParts{charge}
    {
    }

    /// The ordered switch-off.
    composition::QuietSequence quiet{{ledger, dispatcher, control}};
    /// The switch-on by listening.
    composition::ListenStarter starter{composition::ListenPorts{
        dispatcher, control, memory.last, preference, quiet}};
    /// The stop of a person.
    composition::ListenStopper stopper{
        {starter, quiet, dispatcher, control}};

    /// A listening command over HTTP at kAsked.
    // uses-cert: stamp GOLD EF8A-D44B-2C7D-433B
    auto play(const svc::TuneTarget& target)
    {
        return starter.start(target, commands::Channel::Http, kAsked);
    }

    /// Whether the preference stored is On.
    // uses-cert: stamp GOLD 13F5-7AC7-6D90-F443
    [[nodiscard]] bool listening() const
    {
        return preference.value == power::AutoPreference::On;
    }
};

}  // namespace listen_test
