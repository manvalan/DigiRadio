// uses-cert: stamp-file GOLD E08A-1C90-2455-83D2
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

/// The source VBUS_STAT of REG0B declares.
enum class InputSource : std::uint8_t {
    /// No input: the board runs from the battery.
    None,
    /// A USB host.
    UsbHost,
    /// An adapter.
    Adapter,
    /// The charger feeds VBUS itself.
    Otg,
    /// A code not recorded for this board, or no reading.
    Unknown,
};

/// The source of the VBUS_STAT bits of the byte of REG0B.
[[nodiscard]] InputSource inputSourceOf(ChargerByte reg0b) noexcept;

/// The two answers of REG0C to two reads in a row (p.45).
// uses-cert: stamp GOLD C4AE-965A-3C2E-E6DA
struct FaultReading {
    /// Answer of the first read: faults latched since the previous read.
    FaultSet latched;
    /// Answer of the second read: faults present now.
    FaultSet present;
};

/// State of the charger at one reading.
// uses-cert: stamp GOLD B89F-78E2-AFA0-13C1
struct ChargerStatus {
    /// Charge phase.
    ChargePhase phase;
    /// Whether the input source is good.
    InputPower input;
    /// The two answers of REG0C.
    FaultReading faults;
    /// The declared input source.
    InputSource source;
};

/// Meaning of the byte of REG0B, with the bytes read from REG0C.
[[nodiscard]] ChargerStatus decodeStatus(
    ChargerByte reg0b, const FaultReading& faults) noexcept;

}  // namespace power
