// uses-cert: stamp-file GOLD 14B8-1DBF-3C82-89F2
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

/// VBUS_STAT of REG0B: what the chip found at the input (p.44).
enum class InputSource : std::uint8_t {
    /// No input.
    None,
    /// A USB host (SDP).
    UsbHost,
    /// An adapter; with PSEL low, as on this board, any input reads so.
    Adapter,
    /// The chip runs the boost output.
    Otg,
    /// A code the datasheet does not name.
    Other,
};

/// THERM_STAT of REG0E.
enum class DieRegulation : std::uint8_t {
    /// The die is below TREG.
    Normal,
    /// The die reached TREG: the charge current is reduced.
    Regulating,
};

/// VDPM_STAT and IDPM_STAT of REG13: whether the input limits act, as with
/// a weak supply or a long cable.
enum class InputLimit : std::uint8_t {
    /// Neither acts.
    None,
    /// The input voltage limit (VINDPM) acts.
    Voltage,
    /// The input current limit (IINDPM or ILIM) acts.
    Current,
    /// Both act.
    Both,
};

/// What the charger says about its own limits.
// uses-cert: stamp GOLD 1F08-3EAB-67C3-3C5D
struct ChargerRegulation {
    /// Thermal regulation of the die.
    DieRegulation die;
    /// Limits of the input.
    InputLimit input;
    /// IDPM_LIM: the input current limit in force, a ceiling and not a
    /// measurement.
    core::Current<core::mA> limit;
};

/// The two answers of REG0C to two reads in a row (p.45).
// uses-cert: stamp GOLD 9EC6-38F1-E4B3-4FCD
struct FaultReading {
    /// Answer of the first read: faults latched since the previous read.
    FaultSet latched;
    /// Answer of the second read: faults present now.
    FaultSet present;
};

/// State of the charger at one reading.
// uses-cert: stamp GOLD 6762-09B0-0D85-A9C7
struct ChargerStatus {
    /// Charge phase.
    ChargePhase phase;
    /// Whether the input source is good.
    InputPower input;
    /// The two answers of REG0C.
    FaultReading faults;
    /// VBUS_STAT.
    InputSource source{InputSource::Other};
};

/// VBUS_STAT of the byte of REG0B.
[[nodiscard]] InputSource inputSourceOf(ChargerByte reg0b) noexcept;

/// IDPM_LIM[5:0] of the byte of REG13.
[[nodiscard]] core::Current<core::mA> inputCurrentLimitOf(
    ChargerByte reg13) noexcept;

/// THERM_STAT of REG0E, and the DPM bits and IDPM_LIM of REG13.
[[nodiscard]] ChargerRegulation regulationOf(
    ChargerByte reg0e, ChargerByte reg13) noexcept;

/// Meaning of the byte of REG0B, with the bytes read from REG0C.
[[nodiscard]] ChargerStatus decodeStatus(
    ChargerByte reg0b, const FaultReading& faults) noexcept;

}  // namespace power
