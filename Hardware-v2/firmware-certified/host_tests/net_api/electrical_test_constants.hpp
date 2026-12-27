// uses-cert: stamp-file GOLD 4262-433C-3998-9D4D
/// @file
/// Values of the tests of the electrical route.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace api_test {

/// Minutes on the input before the unplug.
constexpr std::uint32_t kPluggedMinutes = 2;

/// Last minute of the half hour on battery that follows.
constexpr std::uint32_t kLastMinute = 32;

/// SOC at the unplug, 1/256 %: 50 %.
constexpr std::uint16_t kStartSoc = 12800;

/// Fall of SOC each minute on battery.
constexpr std::uint16_t kFallPerMinute = 21;

/// REG13 with IDPM_LIM code 8: 500 mA.
constexpr std::uint8_t kLimitByte = 0x08;

/// Rounds of the bus test: one a second, past the first minute.
constexpr std::uint32_t kRounds = 61;

/// A SOC of the longest number.
constexpr std::uint16_t kLongestSoc = 65535;

/// VCELL below SYS_MIN, in millivolts.
constexpr std::int32_t kLowCellMv = 3700;

/// First minute of the page tests, of the longest numbers.
constexpr std::uint32_t kLateMinute = 4000000000U;

/// Minutes of history of the page tests: past one page.
constexpr std::uint32_t kPastOnePage = 75;

/// The answer on battery after half an hour.
constexpr std::string_view kBatteryBody =
    R"({"history_since_boot":true,"capacity":{"charge":{"value":3000,)"
    R"("unit":"mAh","kind":"nameplate"},"energy":{"value":11100,)"
    R"("unit":"mWh","kind":"nameplate"}},"input":{"present":false,)"
    R"("type":"other","current_limit":{"value":500,"unit":"mA",)"
    R"("kind":"limit","step":50,"source":"bq25896_idpm_lim"},)"
    R"("limited":"none"},"system":{"voltage":{"value":3884,"unit":"mV",)"
    R"("kind":"measured","step":20,"source":"bq25896_adc"}},)"
    R"("battery":{"voltage_charger":{"value":3804,"unit":"mV",)"
    R"("kind":"measured","step":20,"source":"bq25896_adc"},)"
    R"("voltage_gauge":{"value":3800,"unit":"mV","kind":"measured",)"
    R"("accuracy":7.5,"accuracy_at_mv":3600,"source":"max17048_vcell"},)"
    R"("percent":{"value":47,"unit":"%","kind":"measured",)"
    R"("method":"rom_model","source":"max17048_soc"},)"
    R"("percent_display":{"value":50,"unit":"%","kind":"measured",)"
    R"("method":"rom_model","source":"max17048_soc"},)"
    R"("rate":{"value":-9984,"unit":"m%/h","kind":"measured","step":208,)"
    R"("source":"max17048_crate"}},"drain":{"current_rate":{"value":300,)"
    R"("unit":"mA","kind":"estimated","method":"gauge_rate",)"
    R"("uncertainty":{"model":"unknown: CRATE not for conversion to )"
    R"(ampere (MAX17048 p.13), nameplate capacity"}},)"
    R"("current_window":{"value":148,"unit":"mA","kind":"estimated",)"
    R"("method":"gauge_window","uncertainty":{"model":)"
    R"("unknown: ROM gauge model, nameplate capacity",)"
    R"("quantization":1}},"power_window":{"value":562,"unit":"mW",)"
    R"("kind":"estimated","method":"gauge_window","uncertainty":)"
    R"({"model":"unknown: ROM gauge model, nameplate capacity"}},)"
    R"("window_minutes":30,"energy_since_unplug":{"value":273,)"
    R"("unit":"mWh","kind":"estimated","method":"gauge_delta",)"
    R"("uncertainty":{"model":)"
    R"("unknown: ROM gauge model, nameplate capacity"}}},)"
    R"("loads":{"analog":"on","listening":"listening"},)"
    R"("notes":["gauge_hibernate_possible"]})";

/// The answer before the first round.
constexpr std::string_view kEmptyBody =
    R"({"history_since_boot":true,"capacity":{"charge":{"value":3000,)"
    R"("unit":"mAh","kind":"nameplate"},"energy":{"value":11100,)"
    R"("unit":"mWh","kind":"nameplate"}},)"
    R"("loads":{"analog":"off","listening":"off"},"notes":[]})";


/// The largest answer of the route, whatever the health card grows to.
constexpr std::size_t kPinnedElectricalBytes = 7920;

}  // namespace api_test
