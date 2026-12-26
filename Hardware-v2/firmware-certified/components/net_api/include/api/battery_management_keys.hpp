// uses-cert: stamp-file GOLD 6D7A-A82D-F4B9-DBAD
/// @file
/// Member names and tokens that the battery management adds to GET
/// /api/system/battery. Values only.
#pragma once

#include <string_view>

namespace api::keys {

/// What feeds the charger, from VBUS_STAT.
constexpr std::string_view kInputType = "input_type";
/// The die of the charger is in thermal regulation.
constexpr std::string_view kThermalRegulation = "thermal_reg";
/// Which input limit the charger works at.
constexpr std::string_view kInputLimit = "input_limit";
/// Whether the gauge holds the board configuration.
constexpr std::string_view kGaugeSetup = "gauge_setup";
/// The alert flags the gauge raised.
constexpr std::string_view kGaugeAlerts = "gauge_alerts";
/// The charge as the app shows it: 0-100 over 0-95 % of the gauge.
constexpr std::string_view kPercentShown = "percent_display";
/// The charge rate of the gauge, in thousandths of a percent per hour.
constexpr std::string_view kRateMilliPercentPerHour = "rate_mpct_h";
/// Seconds left to the cut charge, on battery alone.
constexpr std::string_view kTimeToEmptyS = "time_to_empty_s";
/// Seconds left to full, while charging.
constexpr std::string_view kTimeToFullS = "time_to_full_s";
/// The charge enable as the keeper left it.
constexpr std::string_view kChargeEnable = "charge_enable";
/// Why the charge is held.
constexpr std::string_view kHoldReason = "hold_reason";
/// Times the charger configuration was written again.
constexpr std::string_view kReapplied = "reapplied";
/// The die temperature of the ESP32, in whole degrees Celsius.
constexpr std::string_view kDieC = "die_c";
/// What the temperature rule made of the die.
constexpr std::string_view kDieRule = "die_rule";
/// The factory calibration of the die sensor, read once at the start.
constexpr std::string_view kDieCal = "die_cal";
/// What the calibration word says.
constexpr std::string_view kCalState = "state";
/// The raw eFuse word, as a number, when it was read.
constexpr std::string_view kCalWord = "word";
/// The offset to subtract, in tenths of a degree Celsius.
constexpr std::string_view kCalOffsetDc = "offset_dc";
/// The die reading less the offset, in tenths of a degree Celsius.
constexpr std::string_view kCalCorrectedDc = "corrected_dc";

}  // namespace api::keys

namespace api::tokens {

/// Values of "input_type", in the order of InputSource.
constexpr std::string_view kSourceNone = "none";
constexpr std::string_view kSourceUsbHost = "usb_host";
constexpr std::string_view kSourceAdapter = "adapter";
constexpr std::string_view kSourceOtg = "otg";
constexpr std::string_view kSourceOther = "other";

/// Values of "input_limit", in the order of InputLimit.
constexpr std::string_view kLimitNone = "none";
constexpr std::string_view kLimitVoltage = "voltage";
constexpr std::string_view kLimitCurrent = "current";
constexpr std::string_view kLimitBoth = "both";

/// Values of "gauge_setup", in the order of GaugeSetup.
constexpr std::string_view kSetupUnknown = "unknown";
constexpr std::string_view kSetupConfigured = "configured";
constexpr std::string_view kSetupFailed = "failed";

/// Values of "gauge_alerts".
constexpr std::string_view kAlertReset = "reset";
constexpr std::string_view kAlertHighVoltage = "high_voltage";
constexpr std::string_view kAlertLowVoltage = "low_voltage";
constexpr std::string_view kAlertResetVoltage = "reset_voltage";
constexpr std::string_view kAlertLowCharge = "low_charge";
constexpr std::string_view kAlertChargeChange = "charge_change";

/// Values of "charge_enable", in the order of ChargeState.
constexpr std::string_view kEnableOff = "off";
constexpr std::string_view kEnableOn = "on";
constexpr std::string_view kEnableUnknown = "unknown";

/// Values of "hold_reason", in the order of ChargeHoldReason.
constexpr std::string_view kHoldNone = "none";
constexpr std::string_view kHoldNotIdentified = "not_identified";
constexpr std::string_view kHoldUnsafeSession = "unsafe_session";
constexpr std::string_view kHoldNotFitted = "not_fitted";
constexpr std::string_view kHoldFault = "fault";
constexpr std::string_view kHoldFaultCooling = "fault_cooling";
constexpr std::string_view kHoldTemperature = "temperature";
constexpr std::string_view kHoldFull = "full";
constexpr std::string_view kHoldUnmanaged = "unmanaged";

/// Reason of a battery refused on a board without a gauge.
constexpr std::string_view kNoGaugeRefusal = "gauge_absent";

/// Values of "die_rule", in the order of TemperatureVerdict.
constexpr std::string_view kDieUnknown = "unknown";
constexpr std::string_view kDieAllowed = "allowed";
constexpr std::string_view kDieTooCold = "too_cold";
constexpr std::string_view kDieTooHot = "too_hot";

/// Values of "state" in "die_cal", in the order of CalibrationState.
constexpr std::string_view kCalAbsent = "absent";
constexpr std::string_view kCalRead = "read";
constexpr std::string_view kCalInvalid = "invalid";

}  // namespace api::tokens
