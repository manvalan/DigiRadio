// uses-cert: stamp-file GOLD 6516-74E8-7D1B-6428
/// @file
/// Ship mode of the BQ25896: the BATFET opened, the board off its cell.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/platform_error.hpp"
#include "power/bq25896_io.hpp"

namespace power {

/// When the BATFET opens after BATFET_DIS.
enum class ShipDelay : std::uint8_t {
    /// At once: only with an input that keeps the board running.
    Immediate,
    /// After tSM_DLY, 10 to 15 s, so the ESP32 can go to sleep first.
    Delayed,
};

/// What an attempt to arm the ship mode found.
enum class ShipOutcome : std::uint8_t {
    /// BATFET_DIS is written: the BATFET opens after the delay.
    Armed,
    /// VBUS_GD read attached: nothing more was written, because the ship
    /// mode must never start with an adapter in.
    InputPresent,
    /// VBUS_GD could not be read: nothing more was written.
    InputUnread,
};

/// The ship mode of one charger, over its register access: every write
/// goes through the identity check of REG14 and is read back. Plugging an
/// adapter in ends the ship mode by itself (p.27, section 9.2.10.2).
// uses-cert: stamp GOLD 8A15-6AB8-4A9D-1835
class Bq25896Ship {
public:
    /// Uses the access of the charger, which must outlive this.
    // uses-cert: stamp GOLD EB07-4C4D-E296-7C21
    explicit Bq25896Ship(Bq25896Io& io) noexcept : io_{io} {}

    /// Reads VBUS_GD, writes BATFET_DLY for the delay, reads VBUS_GD again,
    /// then writes BATFET_DIS 1; each write is read back (p.42, p.48). An
    /// input present or unread stops before the next write and is the
    /// outcome; a write that did not hold is the error.
    [[nodiscard]] platform::PlatformResult<ShipOutcome> enter(
        ShipDelay delay);

    /// Writes BATFET_DIS 0 and reads it back: an armed ship mode that has
    /// not opened the BATFET yet is called off.
    [[nodiscard]] platform::PlatformStatus leave();

    /// Calls leave() only when BATFET_DIS reads 1: a ship mode armed before
    /// an adapter came in never keeps the cell off a running board.
    [[nodiscard]] platform::PlatformStatus reconnect();

private:
    /// Why the ship mode may not go on now; nothing when VBUS_GD reads
    /// detached.
    [[nodiscard]] std::optional<ShipOutcome> inputBlock();

    Bq25896Io& io_;
};

}  // namespace power
