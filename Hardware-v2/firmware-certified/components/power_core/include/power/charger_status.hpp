// uses-cert: stamp-file GOLD 190D-5BEF-3938-C4ED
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

/// The two answers of REG0C to two reads in a row (p.45).
// uses-cert: stamp GOLD C172-1884-D737-FD9C
struct FaultReading {
    /// Answer of the first read: faults latched since the previous read.
    std::uint8_t latched;
    /// Answer of the second read: faults present now.
    std::uint8_t current;
};

/// State of the charger at one reading.
// uses-cert: stamp GOLD 8224-21B4-EA69-269B
struct ChargerStatus {
    /// Charge phase.
    ChargePhase phase;
    /// True when the input source is good (PG_STAT).
    bool powerGood;
    /// Bytes of REG0C; see the fault bits in bq25896_registers.hpp.
    FaultReading faults;
};

/// Meaning of the byte of REG0B, with the bytes read from REG0C.
[[nodiscard]] ChargerStatus decodeStatus(
    std::uint8_t reg0b, const FaultReading& faults) noexcept;

}  // namespace power
