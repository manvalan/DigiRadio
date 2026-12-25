// uses-cert: stamp-file GOLD 948D-A05D-18A1-E4B0
/// @file
/// Writes the estimates and the series.

#include <cstdint>
#include <string_view>

#include "api/electrical_codec.hpp"
#include "api/electrical_keys.hpp"
#include "power/electrical_constants.hpp"
#include "power/max17048_registers.hpp"

namespace api {

namespace {

/// One estimate and how it was made.
// uses-cert: stamp GOLD 0960-BFB2-2BE7-7ED1
struct Estimate {
    /// The number.
    std::int64_t value;
    /// Its unit.
    std::string_view unit;
    /// The method.
    std::string_view method;
};

/// {"value","unit","kind":"estimated","method","uncertainty"}.
// uses-cert: stamp GOLD FD05-C95F-FE94-AADA
JsonBuilder estimateOf(
    const Estimate& estimate, const JsonBuilder& uncertainty)
{
    JsonBuilder object;
    object.addSigned(keys::kValue, estimate.value);
    object.addText(keys::kUnit, estimate.unit);
    object.addText(keys::kKind, tokens::kEstimated);
    object.addText(keys::kMethod, estimate.method);
    object.addObject(keys::kUncertainty, uncertainty);
    return object;
}

/// An uncertainty of which only the reason is known.
// uses-cert: stamp GOLD 5D1E-A002-54B7-5020
JsonBuilder unknownModel(std::string_view reason)
{
    JsonBuilder object;
    object.addText(keys::kModel, reason);
    return object;
}

/// "current_window", "power_window" and "window_minutes".
// uses-cert: stamp GOLD F1F8-180D-4170-8932
void addWindow(JsonBuilder& object, const power::WindowEstimate& window)
{
    JsonBuilder error = unknownModel(tokens::kModelNotMeasured);
    error.addSigned(keys::kQuantization, window.quantization.value());
    object.addObject(
        keys::kCurrentWindow,
        estimateOf({window.current.value(), tokens::kMilliamperes,
                    tokens::kGaugeWindow},
                   error));
    object.addObject(
        keys::kPowerWindow,
        estimateOf({window.power.value(), tokens::kMilliwatts,
                    tokens::kGaugeWindow},
                   unknownModel(tokens::kModelNotMeasured)));
    object.addSigned(
        keys::kWindowMinutes,
        window.span.value() / power::kHistoryPeriod.value());
}

/// "energy_since_unplug".
// uses-cert: stamp GOLD 611B-4153-1507-2E5D
void addEnergy(JsonBuilder& object, core::Energy<core::mWh> energy)
{
    object.addObject(
        keys::kEnergySinceUnplug,
        estimateOf({energy.value(), tokens::kMilliwattHours,
                    tokens::kGaugeDelta},
                   unknownModel(tokens::kModelNotMeasured)));
}

/// A value of the series, or null when its bit is not set.
// uses-cert: stamp GOLD 06F5-73C8-3738-7D31
void addCell(JsonArrayBuilder& row, const power::SampleFlags& flags,
             power::SampleFlag flag, std::int64_t value)
{
    if (flags.has(flag)) {
        row.addSigned(value);
    } else {
        row.addNull();
    }
}

/// The columns the gauge gives.
// uses-cert: stamp GOLD 3B64-6028-7610-99C9
void addGaugeCells(JsonArrayBuilder& row, const power::ElectricalSample& s)
{
    using power::SampleFlag;
    addCell(row, s.flags, SampleFlag::Gauge, s.gauge.charge.value());
    addCell(row, s.flags, SampleFlag::Gauge, s.gauge.cell.get().value());
    addCell(row, s.flags, SampleFlag::Rate,
            std::int64_t{s.gauge.rate.value()} *
                power::kRateStepMilliPercentPerHour);
}

/// The columns the charger gives; VBUS and the charge current only when
/// VBUS was there, as the route leaves charge_current out without it.
// uses-cert: stamp GOLD 84E4-E83B-990F-CBD8
void addChargerCells(JsonArrayBuilder& row, const power::ElectricalSample& s)
{
    using power::SampleFlag;
    addCell(row, s.flags, SampleFlag::Adc, s.adc.system.get().value());
    if (s.flags.has(SampleFlag::VbusPresent)) {
        addCell(row, s.flags, SampleFlag::Adc, s.adc.input.get().value());
        addCell(row, s.flags, SampleFlag::Adc, s.adc.charge.get().value());
    } else {
        row.addNull();
        row.addNull();
    }
}

/// One row, in the order of tokens::kHistoryColumns.
// uses-cert: stamp GOLD 82B2-F771-EE7E-76E2
JsonArrayBuilder rowOf(const HistoryRow& entry)
{
    using power::SampleFlag;
    const power::SampleFlags& flags = entry.sample.flags;
    JsonArrayBuilder row;
    row.addSigned(entry.minute.value());
    addGaugeCells(row, entry.sample);
    addChargerCells(row, entry.sample);
    if (flags.has(SampleFlag::VbusRead)) {
        row.addBool({flags.has(SampleFlag::VbusPresent)});
    } else {
        row.addNull();
    }
    row.addBool({flags.has(SampleFlag::AnalogOn)});
    row.addBool({flags.has(SampleFlag::Listening)});
    return row;
}

/// The names of the columns.
// uses-cert: stamp GOLD 97F1-9353-F8A4-B851
JsonArrayBuilder columnNames()
{
    JsonArrayBuilder names;
    for (const std::string_view column : tokens::kHistoryColumns) {
        names.addText(column);
    }
    return names;
}

}  // namespace

// uses-cert: stamp GOLD 3505-152F-477A-9C8D
void addDrain(JsonBuilder& body, const power::DrainFigures& drain)
{
    if (!drain.rate && !drain.window && !drain.sinceUnplug) {
        return;
    }
    JsonBuilder object;
    if (drain.rate) {
        object.addObject(
            keys::kCurrentRate,
            estimateOf({drain.rate->value(), tokens::kMilliamperes,
                        tokens::kGaugeRate},
                       unknownModel(tokens::kCrateNotCurrent)));
    }
    if (drain.window) {
        addWindow(object, *drain.window);
    }
    if (drain.sinceUnplug) {
        addEnergy(object, *drain.sinceUnplug);
    }
    body.addObject(keys::kDrain, object);
}

// uses-cert: stamp GOLD B715-B024-ECB7-8F20
void addHistory(JsonBuilder& body, const HistoryPage& page)
{
    JsonArrayBuilder rows;
    for (std::size_t row = 0; row < page.count; ++row) {
        rows.addArray(rowOf(page.rows[row]));
    }
    JsonBuilder history;
    history.addSigned(keys::kPeriodS, power::kHistoryPeriod.value());
    history.addUnsigned(keys::kSamples, page.total);
    history.addArray(keys::kColumns, columnNames());
    history.addArray(keys::kRows, rows);
    if (page.next) {
        history.addUnsigned(keys::kNext, page.next->value());
    }
    body.addObject(keys::kHistory, history);
}

}  // namespace api
