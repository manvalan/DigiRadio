// uses-cert: stamp-file GOLD 8449-3F10-07E5-77F0
/// @file
/// Charge phase, input and faults as the BQ25896 reports them.
#pragma once

#include <cstdint>

#include "power/bq25896_registers.hpp"
#include "power/fault_set.hpp"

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

/// PG_STAT of REG0B.
enum class InputPower : std::uint8_t {
    /// The input source is not good.
    NotGood,
    /// The input source is good.
    Good,
};

/// The two answers of REG0C to two reads in a row (p.45).
// uses-cert: stamp GOLD C4AE-965A-3C2E-E6DA
struct FaultReading {
    /// Answer of the first read: faults latched since the previous read.
    FaultSet latched;
    /// Answer of the second read: faults present now.
    FaultSet present;
};

/// State of the charger at one reading.
// uses-cert: stamp GOLD 0B99-331B-7802-5F3F
struct ChargerStatus {
    /// Charge phase.
    ChargePhase phase;
    /// Whether the input source is good.
    InputPower input;
    /// The two answers of REG0C.
    FaultReading faults;
};

/// Meaning of the byte of REG0B, with the bytes read from REG0C.
[[nodiscard]] ChargerStatus decodeStatus(
    ChargerByte reg0b, const FaultReading& faults) noexcept;

}  // namespace power
