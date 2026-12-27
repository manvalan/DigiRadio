// uses-cert: stamp-file GOLD BFC7-3CED-63AE-3E25
/// @file
/// The words of the battery shutdown (ship mode of the BQ25896) and the
/// trace of one shutdown, kept across the shutdown (ship-mode-batteria.md).
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charger_measurements.hpp"
#include "power/ship_mode_constants.hpp"

namespace power {

/// Where the shutdown stands.
enum class ShipState : std::uint8_t {
    /// Waiting for every condition to hold.
    Idle,
    /// Writing the trace before the charger is touched.
    Tracing,
    /// Arming the delay of BATFET_DIS.
    Delaying,
    /// About to turn the BATFET off.
    Armed,
    /// The BATFET is off; the board should die within kShipWait.
    Waiting,
    /// The second and last try, without the delay.
    Retrying,
    /// The shutdown did not happen; final until a restart or VBUS.
    Refused,
    /// VBUS came back during the wait; final until a restart.
    Cancelled,
};

/// Why the shutdown was asked.
enum class ShipReason : std::uint8_t {
    /// The battery stayed critical without input.
    BatteryCritical,
    /// A person put the radio away (messa-a-riposo.md).
    Storage,
};

/// Whether BATFET_DIS acts after tSM_DLY or at once.
enum class ShipDelay : std::uint8_t { Delayed, Immediate };

/// The step at which a shutdown stopped.
enum class ShipStep : std::uint8_t {
    None,
    ReadInput,
    Delay,
    Disable,
    Wait,
    Retry,
    Cancel,
};

/// REG09 of the charger as read back: only BATFET_DLY (bit 3) and
/// BATFET_DIS (bit 5) carry the shutdown.
using ShipBits = ChargerByte;

/// What one shutdown did, as it is kept across it.
// uses-cert: stamp GOLD 0C44-7C24-AF9A-BB16
struct ShutdownTrace {
    /// Why it was asked.
    ShipReason reason{ShipReason::BatteryCritical};
    /// Where it stopped.
    ShipStep step{ShipStep::None};
    /// The state it was in when the trace was written.
    ShipState state{ShipState::Idle};
    /// REG09 before the first write.
    ShipBits before{0};
    /// REG09 after the last write.
    ShipBits after{0};
    /// VBUS_GD at the last reading.
    VbusPresence vbus{VbusPresence::Absent};
    /// Time since the boot; kTraceSecondsMax stands for at least that.
    core::Delay<core::s> sinceBoot{0};

    /// Same trace.
    [[nodiscard]] bool operator==(const ShutdownTrace&) const = default;
};

/// A trace as it is stored.
using ShutdownTraceBlob = std::array<std::uint8_t, kShutdownTraceBytes>;

/// The stored bytes of a trace; a longer time is stored as kTraceSecondsMax.
[[nodiscard]] ShutdownTraceBlob encodeTrace(
    const ShutdownTrace& trace) noexcept;

/// The trace of stored bytes; nothing when a byte names no value.
[[nodiscard]] std::optional<ShutdownTrace> decodeTrace(
    const ShutdownTraceBlob& blob) noexcept;

}  // namespace power
