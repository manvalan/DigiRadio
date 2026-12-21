// uses-cert: stamp-file GOLD A508-CC85-CF9B-B47F
/// @file
/// Charge phase, input and faults as the BQ25896 reports them.
#pragma once

#include <cstdint>

namespace power {

/// CHRG_STAT of REG0B; the order is the code of the chip.
enum class ChargePhase : std::uint8_t {
    /// The battery is not being charged.
    NotCharging,
    /// The battery is low and takes the pre-charge current.
    PreCharge,
    /// The battery takes the fast charge current.
    FastCharge,
    /// Charge termination is done.
    Done,
};

/// State of the charger at one reading.
// uses-cert: stamp GOLD 79AE-C0BB-00AE-3D3C
struct ChargerStatus {
    /// Charge phase.
    ChargePhase phase;
    /// True when the input source is good (PG_STAT).
    bool powerGood;
    /// Byte of REG0C as read; see the fault bits in bq25896_registers.hpp.
    std::uint8_t faults;
};

/// Meaning of the bytes of REG0B and REG0C.
[[nodiscard]] ChargerStatus decodeStatus(
    std::uint8_t reg0b, std::uint8_t reg0c) noexcept;

}  // namespace power
