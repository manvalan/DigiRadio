// uses-cert: stamp-file GOLD 8E15-329F-29EF-5F75
/// @file
/// The fields the board writes into the charger after the charge current
/// and the watchdog, each read back: the charge voltage limit, the system
/// voltage, the pre-charge
/// and termination currents, the safety timer and the thermal limit.
#pragma once

#include <array>

#include "power/bq25896_registers.hpp"
#include "power/charge_profile_constants.hpp"
#include "power/field_write.hpp"

namespace power {

/// The charge voltage limit; BATLOWV and VRECHG keep what they hold.
constexpr FieldWrite kChargeVoltageField = FieldWrite::within(
    kRegChargeVoltage, kChargeVoltageMask,
    ChargerByte{static_cast<std::uint8_t>(kChargeVoltageCode
                                          << kChargeVoltageShift)});

/// The lowest system voltage of the board.
constexpr FieldWrite kSafeSysMinField = FieldWrite::within(
    kRegPowerOnConfig, kSysMinMask,
    ChargerByte{kSafeSysMinCode << kSysMinShift});

/// Pre-charge and termination currents, one register.
constexpr FieldWrite kTerminationField = FieldWrite::within(
    kRegChargeTermination, ChargerByte{static_cast<std::uint8_t>(
                               kPrechargeMask.value() |
                               kTerminationMask.value())},
    ChargerByte{static_cast<std::uint8_t>(
        (kSafePrechargeCode << kPrechargeShift) | kSafeTerminationCode)});

/// The safety timer on, at 8 hours.
constexpr FieldWrite kSafetyTimerField = FieldWrite::within(
    kRegTimerControl, ChargerByte{static_cast<std::uint8_t>(
                          kTimerEnableBit.value() |
                          kChargeTimerMask.value())},
    ChargerByte{static_cast<std::uint8_t>(
        kTimerEnableBit.value() |
        (kChargeTimer8hCode << kChargeTimerShift))});

/// Thermal regulation of the die at 80 degrees Celsius: the charger sits
/// next to the cell in the case.
constexpr FieldWrite kThermalLimitField = FieldWrite::within(
    kRegThermalControl, kThermalLimitMask, ChargerByte{kThermalLimit80Code});

/// Number of fields of the profile.
constexpr std::size_t kChargeProfileFields = 5;

/// The profile, in the order it is written.
constexpr std::array<FieldWrite, kChargeProfileFields> kChargeProfile{
    kChargeVoltageField, kSafeSysMinField, kTerminationField,
    kSafetyTimerField, kThermalLimitField};

}  // namespace power
