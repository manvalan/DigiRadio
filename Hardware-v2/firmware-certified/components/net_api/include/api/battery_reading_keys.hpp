// uses-cert: stamp-file GOLD 695E-7004-F43A-51A4
/// @file
/// Member names and tokens of GET /api/system/battery.
#pragma once

#include <string_view>

namespace api::keys {

/// Members of the battery reading; "valid" and "percent" are above.
constexpr std::string_view kFitted = "fitted";
constexpr std::string_view kGauge = "gauge";
constexpr std::string_view kPercentX256 = "percent_x256";
constexpr std::string_view kBatteryMv = "battery_mv";
constexpr std::string_view kChargerValid = "charger_valid";
constexpr std::string_view kUsb = "usb";
constexpr std::string_view kPowerGood = "power_good";
constexpr std::string_view kCharge = "charge";
constexpr std::string_view kChargeMa = "charge_ma";
constexpr std::string_view kVbatMv = "vbat_mv";
constexpr std::string_view kSysMv = "sys_mv";
constexpr std::string_view kVbusMv = "vbus_mv";
constexpr std::string_view kTemp = "temp";
constexpr std::string_view kFaults = "faults";

}  // namespace api::keys

namespace api::tokens {

/// Values of "gauge" of the battery reading.
constexpr std::string_view kGaugePresent = "present";
constexpr std::string_view kGaugeAbsent = "absent";
constexpr std::string_view kNotAGauge = "not_a_gauge";
constexpr std::string_view kBusError = "bus_error";
constexpr std::string_view kGaugeUnknown = "unknown";

/// Values of "charge".
constexpr std::string_view kNotCharging = "not_charging";
constexpr std::string_view kPrecharge = "precharge";
constexpr std::string_view kCharging = "charging";

/// Values of "temp"; "full" of "charge" is above.
constexpr std::string_view kNormal = "normal";
constexpr std::string_view kWarm = "warm";
constexpr std::string_view kCool = "cool";
constexpr std::string_view kCold = "cold";
constexpr std::string_view kHot = "hot";

/// Values of "faults".
constexpr std::string_view kWatchdog = "watchdog";
constexpr std::string_view kBoost = "boost";
constexpr std::string_view kInputFault = "input";
constexpr std::string_view kThermalFault = "thermal";
constexpr std::string_view kSafetyTimer = "safety_timer";
constexpr std::string_view kBatteryOvp = "battery_ovp";
constexpr std::string_view kNtcWarm = "ntc_warm";
constexpr std::string_view kNtcCool = "ntc_cool";
constexpr std::string_view kNtcCold = "ntc_cold";
constexpr std::string_view kNtcHot = "ntc_hot";

}  // namespace api::tokens
