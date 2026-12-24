// uses-cert: stamp-file GOLD 645A-4F78-E362-7A52
/// @file
/// Writes the members of the battery management.

#include "api/battery_management_codec.hpp"

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

#include "api/battery_management_keys.hpp"
#include "power/battery_runtime.hpp"
#include "power/charge_level.hpp"
#include "power/max17048_registers.hpp"

namespace api {

namespace {

/// Words of InputSource, indexed by its value.
constexpr auto kSourceWords = std::to_array<std::string_view>(
    {tokens::kSourceNone, tokens::kSourceUsbHost, tokens::kSourceAdapter,
     tokens::kSourceOtg, tokens::kSourceOther});

/// Words of InputLimit, indexed by its value.
constexpr auto kLimitWords = std::to_array<std::string_view>(
    {tokens::kLimitNone, tokens::kLimitVoltage, tokens::kLimitCurrent,
     tokens::kLimitBoth});

/// Words of GaugeSetup, indexed by its value.
constexpr auto kSetupWords = std::to_array<std::string_view>(
    {tokens::kSetupUnknown, tokens::kSetupConfigured,
     tokens::kSetupFailed});

/// Words of ChargeState, indexed by its value.
constexpr auto kEnableWords = std::to_array<std::string_view>(
    {tokens::kEnableOff, tokens::kEnableOn, tokens::kEnableUnknown});

/// Words of ChargeHoldReason, indexed by its value.
constexpr auto kHoldWords = std::to_array<std::string_view>(
    {tokens::kHoldNone, tokens::kHoldNotIdentified,
     tokens::kHoldUnsafeSession, tokens::kHoldNotFitted, tokens::kHoldFault,
     tokens::kHoldFaultCooling, tokens::kHoldTemperature,
     tokens::kHoldFull});

/// Words of TemperatureVerdict, indexed by its value.
constexpr auto kVerdictWords = std::to_array<std::string_view>(
    {tokens::kDieUnknown, tokens::kDieAllowed, tokens::kDieTooCold,
     tokens::kDieTooHot});

/// One STATUS flag and its word.
// uses-cert: stamp GOLD CA70-EB9E-AE74-E36A
struct AlertWord {
    /// The flag in STATUS.
    power::GaugeWord flag;
    /// Its word in "gauge_alerts".
    std::string_view word;
};

/// The STATUS flags "gauge_alerts" lists, in the order of their bits.
constexpr auto kAlertWords = std::to_array<AlertWord>({
    {power::kStatusResetBit, tokens::kAlertReset},
    {power::kStatusHighBit, tokens::kAlertHighVoltage},
    {power::kStatusLowBit, tokens::kAlertLowVoltage},
    {power::kStatusVoltageResetBit, tokens::kAlertResetVoltage},
    {power::kStatusLowChargeBit, tokens::kAlertLowCharge},
    {power::kStatusChangeBit, tokens::kAlertChargeChange},
});

/// The word of an enum value, from the table in its order.
template <typename Value, std::size_t Size>
// uses-cert: stamp GOLD 98CB-85B6-3E3D-CB85
std::string_view wordOf(const std::array<std::string_view, Size>& words,
                        Value value) noexcept
{
    return words[std::to_underlying(value)];
}

/// The raised flags of STATUS, by name.
// uses-cert: stamp GOLD 9EB5-8437-73F4-1D95
JsonArrayBuilder alertNames(const power::GaugeFlags& flags)
{
    JsonArrayBuilder list;
    for (const AlertWord& alert : kAlertWords) {
        if (flags.raised(alert.flag)) {
            list.addText(alert.word);
        }
    }
    return list;
}

/// "time_to_empty_s" or "time_to_full_s", when there is an estimate.
// uses-cert: stamp GOLD 43D9-C15F-C0BB-6834
void addRuntime(JsonBuilder& body, const power::BatteryLevel& level,
                std::optional<power::VbusPresence> input)
{
    const auto runtime = power::batteryRuntime(level, input);
    if (!runtime.has_value()) {
        return;
    }
    body.addSigned(runtime->kind == power::RuntimeKind::ToEmpty
                       ? keys::kTimeToEmptyS
                       : keys::kTimeToFullS,
                   runtime->left.value());
}

}  // namespace

// uses-cert: stamp GOLD 1990-E7AC-33CF-196E
void addChargerManagement(JsonBuilder& body,
                          const power::ChargerReading& reading)
{
    body.addText(keys::kInputType,
                 wordOf(kSourceWords, reading.status.source));
    if (!reading.regulation.has_value()) {
        return;
    }
    body.addBool(keys::kThermalRegulation,
                 {reading.regulation->die ==
                  power::DieRegulation::Regulating});
    body.addText(keys::kInputLimit,
                 wordOf(kLimitWords, reading.regulation->input));
}

// uses-cert: stamp GOLD C7E2-6CD8-AC17-550E
void addGaugeManagement(JsonBuilder& body, const power::BatteryLevel& level,
                        std::optional<power::VbusPresence> input,
                        const std::optional<power::FullCharge>& full)
{
    const power::GaugeService& service = level.service;
    body.addUnsigned(keys::kPercentShown,
                     power::shownCharge(level.charge, full).value());
    body.addText(keys::kGaugeSetup, wordOf(kSetupWords, service.setup));
    if (service.flags.has_value()) {
        body.addArray(keys::kGaugeAlerts, alertNames(*service.flags));
    }
    if (service.rate.has_value()) {
        body.addSigned(keys::kRateMilliPercentPerHour,
                       std::int64_t{service.rate->value()} *
                           power::kRateStepMilliPercentPerHour);
    }
    addRuntime(body, level, input);
}

// uses-cert: stamp GOLD 9877-FE84-A830-D1E7
void addKeeperDecision(JsonBuilder& body,
                       const power::ChargeDecision& decision)
{
    body.addText(keys::kChargeEnable, wordOf(kEnableWords, decision.state));
    body.addText(keys::kHoldReason, wordOf(kHoldWords, decision.reason));
    body.addUnsigned(keys::kReapplied, decision.reapplied.value());
    body.addText(keys::kDieRule,
                 wordOf(kVerdictWords, decision.temperature.verdict));
    if (decision.temperature.reading.has_value()) {
        body.addSigned(keys::kDieC, decision.temperature.reading->fromOrigin()
                                        .value());
    }
}

}  // namespace api
