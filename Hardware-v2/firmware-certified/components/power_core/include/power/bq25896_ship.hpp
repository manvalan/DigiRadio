// uses-cert: stamp-file GOLD 8CFE-0AAE-6DF6-9479
/// @file
/// Ship mode of the BQ25896: the BATFET opened, the board off its cell.
#pragma once

#include <cstdint>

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

/// The ship mode of one charger, over its register access: every write
/// goes through the identity check of REG14 and is read back. Plugging an
/// adapter in ends the ship mode by itself (p.27, section 9.2.10.2).
// uses-cert: stamp GOLD 7FB2-C94F-6A3D-01FB
class Bq25896Ship {
public:
    /// Uses the access of the charger, which must outlive this.
    // uses-cert: stamp GOLD EB07-4C4D-E296-7C21
    explicit Bq25896Ship(Bq25896Io& io) noexcept : io_{io} {}

    /// Writes BATFET_DLY for the delay, then BATFET_DIS 1, each read back
    /// (p.42). A failure stops at the first write that did not hold.
    [[nodiscard]] platform::PlatformStatus enter(ShipDelay delay);

    /// Writes BATFET_DIS 0 and reads it back: an armed ship mode that has
    /// not opened the BATFET yet is called off.
    [[nodiscard]] platform::PlatformStatus leave();

private:
    Bq25896Io& io_;
};

}  // namespace power
