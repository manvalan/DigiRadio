// uses-cert: stamp-file GOLD 4116-6E21-87A0-CA9A
/// @file
/// Watches who listens and switches the radio off on battery when nobody
/// does.
#pragma once

#include <mutex>

#include "boot/wifi_roaming.hpp"
#include "composition/quiet_sequence.hpp"
#include "compose/standby_ledger.hpp"
#include "core/periodic.hpp"
#include "power/battery_state.hpp"
#include "power/i_analog_control.hpp"
#include "power/idle_off.hpp"
#include "power/power_status_cell.hpp"
#include "svc/speaker_listening.hpp"

namespace composition {

/// What the keeper only reads. All of it outlives the keeper.
// uses-cert: stamp GOLD 4B95-7D17-71B0-6DD2
struct IdleSensors {
    /// The analog domain, only asked.
    const power::IAnalogControl& control;
    /// What the speaker says.
    const svc::ISpeakerListening& speaker;
    /// Whether the output is in standby.
    const compose::StandbyLedger& output;
    /// The charger reading of the last round: USB or battery.
    const power::PowerStatusCell& power;
    /// Whether a critical battery holds the domain off.
    const power::BatteryLatch& battery;
    /// Whether an update is being received.
    const boot::IOtaState& update;
    /// Whether the idle rule switches anything off.
    power::IdleOffRule rule{power::kIdleOffEnabled};
};

/// A step of the services loop, and the view the health card reads.
// uses-cert: stamp GOLD F222-3226-FA46-395C
class IdleOffKeeper final : public core::IPeriodic,
                            public power::IListeningView {
public:
    /// Both outlive the keeper.
    IdleOffKeeper(const IdleSensors& sensors, QuietSequence& quiet) noexcept;

    /// Reads once and asks the switch-off when the idle rule says so.
    void tick(core::Instant<core::ms> now) override;

    /// The listening as of the last tick; Stopping as soon as it is.
    [[nodiscard]] power::ListeningView view(
        core::Instant<core::ms> now) const override;

private:
    /// What the radio is doing now. An unread charger counts as USB.
    [[nodiscard]] power::ListeningReadings read(
        core::Instant<core::ms> now) const;

    /// Records why the domain went off when the sequence did not do it.
    void noteOtherOff(power::AnalogState analog);

    /// Applies the idle rule to the readings.
    void judge(const power::ListeningReadings& readings,
               core::Instant<core::ms> now);

    /// A play since the last round ends the idle period.
    void restartOnPlay();

    IdleSensors sensors_;
    QuietSequence& quiet_;
    power::IdleOffPolicy policy_;
    PlayCount seen_{};
    power::ListeningState state_{power::ListeningState::Off};
    mutable std::mutex mutex_;
};

}  // namespace composition
