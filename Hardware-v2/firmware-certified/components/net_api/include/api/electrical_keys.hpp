// uses-cert: stamp-file GOLD 6668-DE30-9B15-42FB
/// @file
/// Member names and tokens of GET /api/system/electrical.
#pragma once

#include <array>
#include <string_view>

namespace api::keys {

/// Top members; "battery" is the group of the cell.
constexpr std::string_view kHistorySinceBoot = "history_since_boot";
constexpr std::string_view kCapacity = "capacity";
constexpr std::string_view kInput = "input";
constexpr std::string_view kSystem = "system";
constexpr std::string_view kBatteryGroup = "battery";
constexpr std::string_view kDrain = "drain";
constexpr std::string_view kLoads = "loads";
constexpr std::string_view kNotes = "notes";
constexpr std::string_view kHistory = "history";

/// Members of a figure.
constexpr std::string_view kValue = "value";
constexpr std::string_view kUnit = "unit";
constexpr std::string_view kKind = "kind";
constexpr std::string_view kStep = "step";
constexpr std::string_view kFigureSource = "source";
constexpr std::string_view kMethod = "method";
constexpr std::string_view kAccuracy = "accuracy";
constexpr std::string_view kAccuracyAtMv = "accuracy_at_mv";
constexpr std::string_view kUncertainty = "uncertainty";
constexpr std::string_view kQuantization = "quantization";
constexpr std::string_view kModel = "model";

/// Members of the capacity.
constexpr std::string_view kCellCharge = "charge";
constexpr std::string_view kCellEnergy = "energy";

/// Members of "input", "system" and "battery".
constexpr std::string_view kPresent = "present";
constexpr std::string_view kVoltage = "voltage";
constexpr std::string_view kType = "type";
constexpr std::string_view kCurrentLimit = "current_limit";
constexpr std::string_view kLimited = "limited";
constexpr std::string_view kVoltageCharger = "voltage_charger";
constexpr std::string_view kVoltageGauge = "voltage_gauge";
constexpr std::string_view kChargeCurrent = "charge_current";
constexpr std::string_view kCharged = "percent";
constexpr std::string_view kChargedShown = "percent_display";
constexpr std::string_view kRate = "rate";

/// Members of "drain".
constexpr std::string_view kCurrentRate = "current_rate";
constexpr std::string_view kCurrentWindow = "current_window";
constexpr std::string_view kPowerWindow = "power_window";
constexpr std::string_view kEnergySinceUnplug = "energy_since_unplug";
constexpr std::string_view kWindowMinutes = "window_minutes";

/// Members of "loads".
constexpr std::string_view kAnalogLoad = "analog";
constexpr std::string_view kListeningLoad = "listening";

/// Members of "history".
constexpr std::string_view kPeriodS = "period_s";
constexpr std::string_view kSamples = "samples";
constexpr std::string_view kColumns = "columns";
constexpr std::string_view kRows = "rows";
constexpr std::string_view kNext = "next";

}  // namespace api::keys

namespace api::tokens {

/// Units.
constexpr std::string_view kMillivolts = "mV";
constexpr std::string_view kMilliamperes = "mA";
constexpr std::string_view kMilliwatts = "mW";
constexpr std::string_view kMilliwattHours = "mWh";
constexpr std::string_view kMilliampereHours = "mAh";
constexpr std::string_view kPercentUnit = "%";
constexpr std::string_view kMilliPercentPerHour = "m%/h";

/// Values of "kind".
constexpr std::string_view kMeasured = "measured";
constexpr std::string_view kEstimated = "estimated";
constexpr std::string_view kLimitKind = "limit";
constexpr std::string_view kNameplate = "nameplate";

/// Values of "source".
constexpr std::string_view kChargerAdc = "bq25896_adc";
constexpr std::string_view kChargerIdpm = "bq25896_idpm_lim";
constexpr std::string_view kGaugeCell = "max17048_vcell";
constexpr std::string_view kGaugeSoc = "max17048_soc";
constexpr std::string_view kGaugeCrate = "max17048_crate";

/// Values of "method"; the percent comes from the model in the chip.
constexpr std::string_view kRomModel = "rom_model";
constexpr std::string_view kGaugeRate = "gauge_rate";
constexpr std::string_view kGaugeWindow = "gauge_window";
constexpr std::string_view kGaugeDelta = "gauge_delta";

/// Why the error of the model is unknown.
constexpr std::string_view kCrateNotCurrent =
    "unknown: CRATE not for conversion to ampere (MAX17048 p.13), "
    "nameplate capacity";
constexpr std::string_view kModelNotMeasured =
    "unknown: ROM gauge model, nameplate capacity";

/// Values of "notes".
constexpr std::string_view kNoSenseOnUsb = "no_current_sense_on_usb";
constexpr std::string_view kAdcOff = "adc_off_below_sys_min";
constexpr std::string_view kGaugeHibernate = "gauge_hibernate_possible";

/// Values of "analog" of the loads are those of health; the columns of the
/// history rows, in their order.
constexpr auto kHistoryColumns = std::to_array<std::string_view>(
    {"minute", "percent_x256", "vcell_mv", "rate_mpct_h", "vsys_mv",
     "vbus_mv", "charge_ma", "usb", "analog", "listening"});

}  // namespace api::tokens
