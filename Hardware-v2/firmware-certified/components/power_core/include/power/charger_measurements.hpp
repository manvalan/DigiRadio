// uses-cert: stamp-file GOLD 81E2-F2E6-C1F5-37C4
/// @file
/// What the ADC of the BQ25896 measured, and whether VBUS is there.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "power/bq25896_registers.hpp"

namespace power {

/// VBUS_GD of REG11.
enum class VbusPresence : std::uint8_t {
    /// Nothing is attached to VBUS.
    Absent,
    /// VBUS is attached.
    Present,
};

/// Results of one finished conversion.
// uses-cert: stamp GOLD DA48-4357-3F70-7BE9
struct ChargerMeasurements {
    /// Battery voltage, BATV of REG0E.
    core::Voltage<core::mV> battery;
    /// System voltage, SYSV of REG0F.
    core::Voltage<core::mV> system;
    /// Input voltage, VBUSV of REG11; it means nothing without VBUS.
    core::Voltage<core::mV> input;
    /// Charge current, ICHGR of REG12.
    core::Current<core::mA> charge;
};

/// Registers that hold the results of a conversion.
constexpr std::size_t kAdcRegisters = 4;

/// REG0E, REG0F, REG11 and REG12 as read.
using AdcBytes = std::array<ChargerByte, kAdcRegisters>;

/// Meaning of the four result registers.
[[nodiscard]] ChargerMeasurements decodeMeasurements(
    const AdcBytes& bytes) noexcept;

}  // namespace power
