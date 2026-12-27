// uses-cert: stamp-file GOLD A8EB-6949-9A94-36A3
/// @file
/// The sequence of the battery shutdown, without any input or output of
/// its own (ship-mode-batteria.md, 7).
#pragma once

#include <optional>

#include "boot/wifi_roaming.hpp"
#include "core/point.hpp"
#include "power/battery_state.hpp"
#include "power/ship_ports.hpp"

namespace power {

/// What the sequence only reads. All of it outlives the sequence.
// uses-cert: stamp GOLD 138A-0DF2-C040-FCC3
struct ShipSensors {
    /// Whether the battery is critical.
    const BatteryLatch& battery;
    /// Whether an update is being received.
    const boot::IOtaState& update;
    /// Whether the image is on trial.
    const IImageTrial& trial;
};

/// What the sequence acts through. Both outlive it.
// uses-cert: stamp GOLD A582-1BDB-8E35-2838
struct ShipPorts {
    /// The shutdown bits of the charger.
    IShipControl& charger;
    /// The trace kept across the shutdown.
    IShutdownTrace& trace;
};

/// When the steps of the sequence began.
// uses-cert: stamp GOLD B764-EE09-F661-6064
struct ShipTimes {
    /// Since when the battery reads critical.
    std::optional<core::Instant<core::ms>> critical{};
    /// When VBUS_GD first read absent.
    std::optional<core::Instant<core::ms>> inputGone{};
    /// When the current wait began.
    std::optional<core::Instant<core::ms>> wait{};
};

/// Cuts the battery through the BATFET of the charger once the battery has
/// been critical for kShipAfterCritical with no input, no update and no
/// image in the first kShipTrialGate of its trial; VBUS is read twice
/// before and again before every write. The trace is written before the
/// charger is touched, once after the first cut that succeeds and once
/// more with a final outcome: at most three writes per shutdown. Refused
/// and Cancelled hold until a restart; VBUS ends Refused. It runs in one
/// task.
// uses-cert: stamp GOLD B293-F46B-1A23-FFBE
class ShipModeEntry {
public:
    /// Takes the ports; touches nothing.
    // uses-cert: stamp GOLD 9A78-A383-8233-B304
    ShipModeEntry(const ShipPorts& ports, const ShipSensors& sensors) noexcept
        : ports_{ports}, sensors_{sensors}
    {
    }

    /// One round of the sequence.
    void step(core::Instant<core::ms> now);

    /// Where the sequence stands.
    // uses-cert: stamp GOLD 833E-1994-9A2F-4B04
    [[nodiscard]] ShipState state() const noexcept { return state_; }

private:
    /// Waits for every condition, then traces and goes on.
    void stepIdle(core::Instant<core::ms> now);

    /// Whether the battery, the update and the trial let it start.
    [[nodiscard]] bool gatesOpen(core::Instant<core::ms> now) const;

    /// Whether VBUS_GD read absent twice, kShipInputRecheck apart.
    [[nodiscard]] bool inputGone(core::Instant<core::ms> now);

    /// Reads VBUS before a write; a present input cancels the sequence.
    [[nodiscard]] bool inputStillGone(core::Instant<core::ms> now);

    /// One step of the writes, by the state.
    void stepCharger(core::Instant<core::ms> now);

    /// Turns the BATFET off, traces it and starts the wait, or goes to the
    /// retry.
    void cutBatfet(core::Instant<core::ms> now);

    /// The second try, then the verdict.
    void stepRetry(core::Instant<core::ms> now);

    /// Goes to the state and writes the trace, REG09 read again.
    void note(ShipState state, ShipStep at, core::Instant<core::ms> now);

    /// Writes the trace as it stands now.
    void traceNow(core::Instant<core::ms> now);

    ShipPorts ports_;
    ShipSensors sensors_;
    ShipState state_{ShipState::Idle};
    ShipTimes times_{};
    ShutdownTrace trace_{};
};

}  // namespace power
