// uses-cert: stamp-file GOLD 2709-585C-C79F-BB12
/// @file
/// Writes the measured figures, the loads and the notes.

#include "api/electrical_codec.hpp"

#include <cstdint>
#include <string_view>
#include <utility>

#include "api/electrical_keys.hpp"
#include "api/input_words.hpp"
#include "power/analog_status.hpp"
#include "power/charge_level.hpp"
#include "power/electrical_constants.hpp"
#include "power/gauge_constants.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_health_constants.hpp"

namespace api {

namespace {

/// One figure read from a chip, or a ceiling it holds.
// uses-cert: stamp GOLD CFCC-6D90-403C-A58D
struct Figure {
    /// The number.
    std::int64_t value;
    /// Its unit.
    std::string_view unit;
    /// Measured, limit or nameplate.
    std::string_view kind;
};

/// {"value","unit","kind"}.
// uses-cert: stamp GOLD 2CFF-7487-5C6D-9361
JsonBuilder figureOf(const Figure& figure)
{
    JsonBuilder object;
    object.addSigned(keys::kValue, figure.value);
    object.addText(keys::kUnit, figure.unit);
    object.addText(keys::kKind, figure.kind);
    return object;
}

/// The figure with the step of the chip and where it comes from.
// uses-cert: stamp GOLD 57D1-26F1-9138-10A6
JsonBuilder steppedOf(
    const Figure& figure, std::int64_t step, std::string_view source)
{
    JsonBuilder object = figureOf(figure);
    object.addSigned(keys::kStep, step);
    object.addText(keys::kFigureSource, source);
    return object;
}

/// A voltage of the ADC of the charger.
// uses-cert: stamp GOLD 3C39-5A88-FCB9-E6C5
JsonBuilder adcVoltage(
    core::Voltage<core::mV> value, core::Voltage<core::mV> step)
{
    return steppedOf({value.value(), tokens::kMillivolts, tokens::kMeasured},
                     step.value(), tokens::kChargerAdc);
}

/// The nameplate figures the estimates use.
// uses-cert: stamp GOLD 9943-EE3C-FEE1-5FD3
JsonBuilder capacity()
{
    JsonBuilder object;
    object.addObject(
        keys::kCellCharge,
        figureOf({power::kCellCapacity.value(), tokens::kMilliampereHours,
                  tokens::kNameplate}));
    object.addObject(
        keys::kCellEnergy,
        figureOf({power::kCellEnergy.value(), tokens::kMilliwattHours,
                  tokens::kNameplate}));
    return object;
}

/// Whether VBUS was read and is there.
// uses-cert: stamp GOLD EB85-E330-4B84-18C7
bool inputThere(const power::ChargerReading& reading)
{
    return reading.vbus == power::VbusPresence::Present;
}

/// "current_limit" and "limited".
// uses-cert: stamp GOLD 713C-3BC9-5C5E-D1AF
void addLimits(JsonBuilder& input, const power::ChargerRegulation& limits)
{
    input.addObject(
        keys::kCurrentLimit,
        steppedOf({limits.limit.value(), tokens::kMilliamperes,
                   tokens::kLimitKind},
                  power::kIdpmStep.value(), tokens::kChargerIdpm));
    input.addText(keys::kLimited,
                  kLimitWords[std::to_underlying(limits.input)]);
}

/// "input", from the charger.
// uses-cert: stamp GOLD 0F1E-B547-148F-DC51
void addInput(JsonBuilder& body, const power::ChargerReading& reading)
{
    JsonBuilder input;
    if (reading.vbus) {
        input.addBool(keys::kPresent, {inputThere(reading)});
    }
    if (inputThere(reading) && reading.measured) {
        input.addObject(keys::kVoltage, adcVoltage(reading.measured->input,
                                                   power::kAdcInputStep));
    }
    input.addText(
        keys::kType,
        kSourceWords[std::to_underlying(reading.status.source)]);
    if (reading.regulation) {
        addLimits(input, *reading.regulation);
    }
    body.addObject(keys::kInput, input);
}

/// "system", from a finished conversion.
// uses-cert: stamp GOLD 9D4C-929C-68E9-69FB
void addSystem(JsonBuilder& body, const power::ChargerReading& reading)
{
    if (!reading.measured) {
        return;
    }
    JsonBuilder system;
    system.addObject(keys::kVoltage, adcVoltage(reading.measured->system,
                                                power::kAdcVoltageStep));
    body.addObject(keys::kSystem, system);
}

/// VBAT and ICHGR of a finished conversion; ICHGR only with VBUS.
// uses-cert: stamp GOLD D345-971E-2CF3-DA23
void addCellAdc(JsonBuilder& cell, const power::ChargerReading& reading)
{
    if (!reading.measured) {
        return;
    }
    cell.addObject(keys::kVoltageCharger,
                   adcVoltage(reading.measured->battery,
                              power::kAdcVoltageStep));
    if (!inputThere(reading)) {
        return;
    }
    cell.addObject(
        keys::kChargeCurrent,
        steppedOf({reading.measured->charge.value(), tokens::kMilliamperes,
                   tokens::kMeasured},
                  power::kAdcCurrentStep.value(), tokens::kChargerAdc));
}

/// VCELL with its accuracy.
// uses-cert: stamp GOLD C0D0-E380-C337-16E0
JsonBuilder gaugeVoltage(const power::BatteryLevel& level)
{
    JsonBuilder object = figureOf(
        {level.voltage.value(), tokens::kMillivolts, tokens::kMeasured});
    object.addDecimal(keys::kAccuracy, kGaugeAccuracyMv);
    object.addSigned(keys::kAccuracyAtMv, kGaugeAccuracyAt.value());
    object.addText(keys::kFigureSource, tokens::kGaugeCell);
    return object;
}

/// A percent the model of the gauge gives.
// uses-cert: stamp GOLD 927D-86F9-4928-2600
JsonBuilder modelPercent(std::int64_t percent)
{
    JsonBuilder object = figureOf(
        {percent, tokens::kPercentUnit, tokens::kMeasured});
    object.addText(keys::kMethod, tokens::kRomModel);
    object.addText(keys::kFigureSource, tokens::kGaugeSoc);
    return object;
}

/// What the gauge gives of the cell.
// uses-cert: stamp GOLD 9D41-633F-75C7-17A7
void addCellGauge(JsonBuilder& cell, const power::BatteryLevel& level,
                  const std::optional<power::FullCharge>& full)
{
    cell.addObject(keys::kVoltageGauge, gaugeVoltage(level));
    cell.addObject(keys::kCharged,
                   modelPercent(level.charge.value() >>
                                power::kGaugeHighByteShift));
    cell.addObject(keys::kChargedShown,
                   modelPercent(
                       power::shownCharge(level.charge, full).value()));
    if (!level.service.rate) {
        return;
    }
    cell.addObject(
        keys::kRate,
        steppedOf({std::int64_t{level.service.rate->value()} *
                       power::kRateStepMilliPercentPerHour,
                   tokens::kMilliPercentPerHour, tokens::kMeasured},
                  power::kRateStepMilliPercentPerHour,
                  tokens::kGaugeCrate));
}

/// "battery", from whichever chip answered.
// uses-cert: stamp GOLD E401-B739-8A73-5A08
void addCell(JsonBuilder& body, const power::PowerReport& report)
{
    const power::PowerStatus& status = report.status;
    if (!status.reading && !status.level) {
        return;
    }
    JsonBuilder cell;
    if (status.reading) {
        addCellAdc(cell, *status.reading);
    }
    if (status.level) {
        addCellGauge(cell, *status.level, report.full);
    }
    body.addObject(keys::kBatteryGroup, cell);
}

/// The groups of the last round.
// uses-cert: stamp GOLD AFCE-B150-7E36-77CC
void addReadings(JsonBuilder& body, const power::PowerReport& report)
{
    if (report.status.reading) {
        addInput(body, *report.status.reading);
        addSystem(body, *report.status.reading);
    }
    addCell(body, report);
}

/// "loads".
// uses-cert: stamp GOLD DA7A-0C2D-DBB1-FA83
JsonBuilder loadWords(const power::Loads& loads)
{
    JsonBuilder object;
    object.addText(keys::kAnalogLoad,
                   loads.analog == power::AnalogState::On
                       ? power::kAnalogOnText
                       : power::kAnalogOffText);
    object.addText(keys::kListeningLoad,
                   power::kListeningWords[std::to_underlying(
                       loads.listening)]);
    return object;
}

/// Whether the cell is at SYS_MIN or below with no input to run the ADC.
// uses-cert: stamp GOLD 12EF-78BB-39F1-E26E
bool adcUnpowered(const power::PowerStatus& status)
{
    return power::onBattery(status) && status.level &&
        status.level->voltage <= power::kSafeSysMin;
}

/// "notes": why figures are missing or may lag.
// uses-cert: stamp GOLD 070A-1367-9008-17E8
JsonArrayBuilder notesOf(const power::PowerStatus& status)
{
    JsonArrayBuilder notes;
    if (status.reading && inputThere(*status.reading)) {
        notes.addText(tokens::kNoSenseOnUsb);
    }
    if (adcUnpowered(status)) {
        notes.addText(tokens::kAdcOff);
    }
    if (status.level) {
        notes.addText(tokens::kGaugeHibernate);
    }
    return notes;
}

}  // namespace

// uses-cert: stamp GOLD 76C8-6B55-1904-DD51
std::string serializeElectrical(const ElectricalAnswer& answer)
{
    JsonBuilder body;
    body.addBool(keys::kHistorySinceBoot, {true});
    body.addObject(keys::kCapacity, capacity());
    if (answer.report) {
        addReadings(body, *answer.report);
    }
    addDrain(body, answer.drain);
    body.addObject(keys::kLoads, loadWords(answer.loads));
    body.addArray(keys::kNotes,
                  notesOf(answer.report ? answer.report->status
                                        : power::PowerStatus{}));
    if (answer.history) {
        addHistory(body, *answer.history);
    }
    return body.str();
}

}  // namespace api
