// uses-cert: stamp-file GOLD 3F34-3B90-3D4F-1BF8
/// @file
/// Writes the members of the battery management.

#include "api/battery_management_codec.hpp"

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

#include "api/battery_management_keys.hpp"
#include "api/input_words.hpp"
#include "power/battery_runtime.hpp"
#include "power/charge_level.hpp"
#include "power/die_calibration_constants.hpp"
#include "power/max17048_registers.hpp"

namespace api {

namespace {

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
     tokens::kHoldFull, tokens::kHoldUnmanaged});
static_assert(kHoldWords.size() ==
                  std::to_underlying(power::ChargeHoldReason::Unmanaged) + 1,
              "kHoldWords needs one word for every ChargeHoldReason");

/// Words of TemperatureVerdict, indexed by its value.
constexpr auto kVerdictWords = std::to_array<std::string_view>(
    {tokens::kDieUnknown, tokens::kDieAllowed, tokens::kDieTooCold,
     tokens::kDieTooHot});

/// Words of CalibrationState, in its order.
constexpr auto kCalibrationWords = std::to_array<std::string_view>(
    {tokens::kCalAbsent, tokens::kCalRead, tokens::kCalInvalid});

/// One STATUS flag and its word.
// uses-cert: stamp GOLD 8458-D824-962D-4D67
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
// uses-cert: stamp GOLD 423C-6EFC-0E33-AFFF
std::string_view wordOf(const std::array<std::string_view, Size>& words,
                        Value value) noexcept
{
    return words[std::to_underlying(value)];
}

/// The raised flags of STATUS, by name.
// uses-cert: stamp GOLD 1571-1751-17F7-4FBE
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
// uses-cert: stamp GOLD 9021-B9A6-87F2-A6AE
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

// uses-cert: stamp GOLD 9099-1669-377B-F304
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

// uses-cert: stamp GOLD 519D-CF4F-DAAE-9B19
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

/// The calibration of the die: the word and the offset only when known.
// uses-cert: stamp GOLD 0C00-2512-52AC-5EC0
JsonBuilder calibrationObject(const power::DieNote& die)
{
    JsonBuilder object;
    object.addText(keys::kCalState,
                   wordOf(kCalibrationWords, die.calibration.state));
    if (die.calibration.word.has_value()) {
        // Only the 10 bits of the field: the rest of word 4 of BLK2 is not
        // the calibration.
        object.addUnsigned(keys::kCalWord, die.calibration.word->bits &
                                               power::kTempCalFieldMask);
    }
    if (die.calibration.offset.has_value()) {
        object.addSigned(keys::kCalOffsetDc, die.calibration.offset->value());
    }
    if (die.corrected.has_value()) {
        object.addSigned(keys::kCalCorrectedDc,
                         die.corrected->fromOrigin().value());
    }
    return object;
}

// uses-cert: stamp GOLD D154-B061-7D48-8372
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
    body.addObject(keys::kDieCal, calibrationObject(decision.temperature));
}

}  // namespace api
