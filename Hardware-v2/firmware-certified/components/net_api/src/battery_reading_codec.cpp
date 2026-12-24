// uses-cert: stamp-file GOLD EC02-6502-900C-9EED
/// @file
/// Writes the battery reading.

#include "api/battery_reading_codec.hpp"

#include <array>
#include <utility>

#include "api/battery_management_codec.hpp"
#include "api/battery_reading_keys.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "power/max17048_registers.hpp"

namespace api {

namespace {

/// Words of ChargePhase, indexed by its value.
constexpr auto kPhaseWords = std::to_array<std::string_view>(
    {tokens::kNotCharging, tokens::kPrecharge, tokens::kCharging,
     tokens::kFull});

/// Words of ThermistorZone, indexed by its value.
constexpr auto kZoneWords = std::to_array<std::string_view>(
    {tokens::kNormal, tokens::kWarm, tokens::kCool, tokens::kCold,
     tokens::kHot});

/// Fault words of ThermistorZone; a normal temperature is no fault.
constexpr auto kZoneFaultWords = std::to_array<std::string_view>(
    {"", tokens::kNtcWarm, tokens::kNtcCool, tokens::kNtcCold,
     tokens::kNtcHot});

/// Fault words of ChargeFault; no fault has no word.
constexpr auto kChargeFaultWords = std::to_array<std::string_view>(
    {"", tokens::kInputFault, tokens::kThermalFault,
     tokens::kSafetyTimer});

/// "present", or why the gauge gave nothing.
// uses-cert: stamp GOLD 1062-CF12-4351-51FE
std::string_view gaugeWord(const power::PowerStatus& status) noexcept
{
    if (status.gauge == power::GaugePresence::Present) {
        return tokens::kGaugePresent;
    }
    switch (status.gaugeFault) {
    case power::GaugeFault::Absent:
        return tokens::kGaugeAbsent;
    case power::GaugeFault::NotAGauge:
        return tokens::kNotAGauge;
    case power::GaugeFault::BusError:
        return tokens::kBusError;
    default:
        return tokens::kGaugeUnknown;
    }
}

/// The members the gauge gives.
// uses-cert: stamp GOLD BF83-9D58-B0F7-DEB1
void addGauge(JsonBuilder& body, const power::PowerStatus& status,
              const std::optional<power::FullCharge>& full)
{
    body.addBool(keys::kValid, {status.level.has_value()});
    body.addText(keys::kGauge, gaugeWord(status));
    if (!status.level) {
        return;
    }
    const auto raw = status.level->charge.value();
    body.addUnsigned(keys::kPercent, raw >> power::kGaugeHighByteShift);
    body.addUnsigned(keys::kPercentX256, raw);
    body.addSigned(keys::kBatteryMv, status.level->voltage.value());
    addGaugeManagement(body, *status.level,
                       status.reading ? status.reading->vbus : std::nullopt,
                       full);
}

/// The members of a finished conversion.
// uses-cert: stamp GOLD D7FA-3BF9-4346-3CD2
void addMeasurements(JsonBuilder& body, const power::ChargerReading& reading)
{
    if (!reading.measured) {
        return;
    }
    const power::ChargerMeasurements& values = *reading.measured;
    body.addSigned(keys::kChargeMa, values.charge.value());
    body.addSigned(keys::kVbatMv, values.battery.value());
    body.addSigned(keys::kSysMv, values.system.value());
    if (reading.vbus == power::VbusPresence::Present) {
        body.addSigned(keys::kVbusMv, values.input.value());
    }
}

/// Adds the word of a value that has one.
// uses-cert: stamp GOLD 2F61-41C9-F101-D1E5
void addWord(JsonArrayBuilder& list, std::string_view word)
{
    if (!word.empty()) {
        list.addText(word);
    }
}

/// The names of the faults of one answer of REG0C.
// uses-cert: stamp GOLD 6521-842D-297C-A263
JsonArrayBuilder faultNames(const power::FaultSet& faults)
{
    using power::FaultState;
    JsonArrayBuilder list;
    if (faults.watchdog() == FaultState::Raised) {
        list.addText(tokens::kWatchdog);
    }
    if (faults.boost() == FaultState::Raised) {
        list.addText(tokens::kBoost);
    }
    addWord(list, kChargeFaultWords[std::to_underlying(faults.charge())]);
    if (faults.battery() == FaultState::Raised) {
        list.addText(tokens::kBatteryOvp);
    }
    if (const auto zone = faults.zone()) {
        addWord(list, kZoneFaultWords[std::to_underlying(*zone)]);
    }
    return list;
}

/// The members the charger gives.
// uses-cert: stamp GOLD A0BB-B2CF-699A-63DF
void addCharger(JsonBuilder& body, const power::ChargerReading& reading)
{
    if (reading.vbus) {
        body.addBool(keys::kUsb,
                     {*reading.vbus == power::VbusPresence::Present});
    }
    body.addBool(keys::kPowerGood,
                 {reading.status.input == power::InputPower::Good});
    body.addText(keys::kCharge,
                 kPhaseWords[std::to_underlying(reading.status.phase)]);
    addMeasurements(body, reading);
    const power::FaultSet& faults = reading.status.faults.present;
    if (const auto zone = faults.zone()) {
        body.addText(keys::kTemp, kZoneWords[std::to_underlying(*zone)]);
    }
    body.addArray(keys::kFaults, faultNames(faults));
    addChargerManagement(body, reading);
}

}  // namespace

// uses-cert: stamp GOLD 9929-CA10-3BB5-4A9E
std::string serializeBattery(const BatteryAnswer& answer)
{
    JsonBuilder body;
    body.addBool(keys::kFitted,
                 {answer.fitted == power::BatteryFitted::Yes});
    addGauge(body, answer.status, answer.full);
    body.addBool(keys::kChargerValid, {answer.status.reading.has_value()});
    if (answer.status.reading) {
        addCharger(body, *answer.status.reading);
    }
    if (answer.charge) {
        addKeeperDecision(body, *answer.charge);
    }
    return body.str();
}

}  // namespace api
