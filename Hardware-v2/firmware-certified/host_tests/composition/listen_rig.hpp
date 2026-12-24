// uses-cert: stamp-file GOLD 2D00-1BC4-806D-09D2
/// @file
/// The starter over the real dispatcher, analog control and gate, with the
/// playback memory and the restore that reads it.
#pragma once

#include <variant>

#include "commands/command_dispatcher.hpp"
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
// uses-cert: stamp GOLD 2138-716A-2327-918A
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

    /// Passes on.
    // uses-cert: stamp GOLD 1D9E-DEFD-69FF-5CDC
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        return control_.turnOff(command);
    }

    /// Passes on.
    // uses-cert: stamp GOLD 7AB6-F7A4-4EB1-8635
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

/// The starter over its real parts.
// uses-cert: stamp GOLD D66F-7B43-1490-208D
struct ListenRig {
    /// A charger start-up that worked, unless told otherwise.
    // uses-cert: stamp GOLD 519E-AA8D-C209-F2C3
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
    composition::ListenStarter starter{composition::ListenPorts{
        dispatcher, control, memory.last, preference}};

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
