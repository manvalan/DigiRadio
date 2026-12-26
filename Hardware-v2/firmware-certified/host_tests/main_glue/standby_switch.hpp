// uses-cert: stamp-file GOLD C40A-AC5D-E81F-4010
/// @file
/// The ordered switch-off of main/ over the gate of the composed radio, on an
/// analog domain whose cut fails.
#pragma once

#include "composition/quiet_sequence.hpp"
#include "dsp_ports/sound_hold_adapter.hpp"
#include "fake_analog_preference.hpp"
#include "main_glue/app_contract_rig.hpp"
#include "power/listening_constants.hpp"

namespace app_test {

/// An analog domain whose switch-off fails: it stays on.
// uses-cert: stamp GOLD 99F0-BDCE-4444-6B60
class StuckOn final : public power::IAnalogControl {
public:
    /// Takes the command.
    // uses-cert: stamp GOLD 224B-553B-CA08-AA52
    platform::PlatformStatus turnOn(const platform::ExplicitCommand&,
                                    core::Instant<core::ms>) override
    {
        return {};
    }

    /// Fails.
    // uses-cert: stamp GOLD 2C38-46CE-7E31-268C
    platform::PlatformStatus turnOff(
        const platform::ExplicitCommand&) override
    {
        return std::unexpected(platform::PlatformError::Driver);
    }

    /// On.
    // uses-cert: stamp GOLD CBF3-58C2-3930-543F
    power::AnalogStatus state(core::Instant<core::ms>) const override
    {
        return {power::AnalogState::On, {}, {}, {}};
    }
};

/// The switch-off and the wake-up of a person.
// uses-cert: stamp GOLD E70C-7371-1CBB-4616
struct StandbySwitch {
    /// The radio must outlive it.
    // uses-cert: stamp GOLD 677F-BCFE-43C2-7DB2
    explicit StandbySwitch(AppRadio& radio)
        : stopping{radio.chip.bench.hold, dsp::HoldReason::Stopping},
          standby{radio.chip.bench.hold, dsp::HoldReason::Standby},
          quiet{{radio.side.listening.standby, dispatcher, domain, stopping,
                 standby}}
    {
    }

    /// A person's stop whose cut fails: the radio stays in standby, on.
    // uses-cert: stamp GOLD 560C-83CB-C2DF-F545
    void stopWithAFailedCut()
    {
        const core::Instant<core::ms> now{core::Delay<core::ms>{0}};
        quiet.begin(
            {power::OffCause::Person, commands::Channel::Http}, now);
        quiet.tick(now + power::kQuietSettle);
    }

    power_test::FakeAnalogPreference preference;
    commands::CommandDispatcher dispatcher{preference};
    StuckOn domain;
    dsp_ports::SoundHoldAdapter stopping;
    dsp_ports::SoundHoldAdapter standby;
    composition::QuietSequence quiet;
};

}  // namespace app_test
