// uses-cert: stamp-file GOLD D8FE-5C93-BCBC-E014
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
// uses-cert: stamp GOLD 07FA-95AC-6E91-E6FA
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
/// The idle switch-off does not wait for the busy flash. Its cut takes the
/// supply from U7 and U14, which nothing writes today: a future write on U7
/// or U14 takes a hold that the cut respects.
// uses-cert: stamp GOLD CF8A-35E5-20DA-AB13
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

    /// At every round: names a switch-off seen now, then remembers how many
    /// causes have been noted so far.
    void noteOtherOff(power::AnalogState analog);

    /// A critical battery wins over any cause; an update is the cause only
    /// when nobody has noted one since the last round.
    void nameOff();

    /// Applies the idle rule to the readings.
    void judge(const power::ListeningReadings& readings,
               core::Instant<core::ms> now);

    /// A play since the last round ends the idle period.
    void restartOnPlay();

    IdleSensors sensors_;
    QuietSequence& quiet_;
    power::IdleOffPolicy policy_;
    PlayCount seen_{};
    OffCount seenOffs_{};
    power::ListeningState state_{power::ListeningState::Off};
    mutable std::mutex mutex_;
};

}  // namespace composition
