// uses-cert: stamp-file GOLD 0A21-67F5-0403-135D
/// @file
/// The starter over the real dispatcher, analog control and gate, with the
/// playback memory and the restore that reads it.
#pragma once

#include <variant>

#include "commands/command_dispatcher.hpp"
#include "../boot_core/fake_restart_pending.hpp"
#include "composition/listen_starter.hpp"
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
#include "svc_shell/locked_playback_memory.hpp"

namespace listen_test {

/// When the listening commands of these tests arrive.
inline constexpr core::Instant<core::ms> kAsked{
    core::Delay<core::ms>{0}};
/// When the domain asked at kAsked has settled.
inline constexpr core::Instant<core::ms> kSettled =
    kAsked + platform::kAnalogSettle;

/// The real analog control, counting the power-ons asked of it.
// uses-cert: stamp GOLD B747-A2CB-975F-4B03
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

    /// Passes on.
    // uses-cert: stamp GOLD 8416-2ECA-0F13-653A
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        return control_.turnOff(command);
    }

    /// Passes on.
    // uses-cert: stamp GOLD 378B-AE87-6F59-4298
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

/// The starter over its real parts.
// uses-cert: stamp GOLD FF5E-0527-500C-B150
struct ListenRig {
    /// A charger start-up that worked, unless told otherwise.
    // uses-cert: stamp GOLD 270E-C6F1-130F-BE1B
    explicit ListenRig(power::ChargeSafety charge = power::ChargeSafety::
                           fromBoot(power::StartupReport{})) noexcept
        : domain{preference, charge}
    {
    }

    power_test::FakeAnalogPreference preference;
    commands::CommandDispatcher dispatcher{preference};
    Domain domain;
    CountingControl control{domain.control};
    Memory memory;
    fakes::FakeRestartPending restart;
    composition::ListenStarter starter{composition::ListenPorts{
        dispatcher, control, memory.last, preference, restart}};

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
