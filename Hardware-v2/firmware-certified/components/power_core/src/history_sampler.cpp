// uses-cert: stamp-file GOLD 6131-51AC-50C2-56D5
/// @file
/// From a round of the monitor to a sample of the history.

#include "power/history_sampler.hpp"

#include "power/electrical_constants.hpp"

namespace power {

namespace {

/// The minute of this instant.
// uses-cert: stamp GOLD 7F1B-1CBB-AAD8-71C3
UptimeMinute minuteOf(core::Instant<core::ms> now) noexcept
{
    const auto uptime = core::truncateTo<core::s>(now.fromOrigin());
    return UptimeMinute{static_cast<UptimeMinute::Rep>(
        uptime.value() / kHistoryPeriod.value())};
}

/// What the gauge gave.
// uses-cert: stamp GOLD 5553-CABD-B937-46BA
void addGauge(ElectricalSample& sample, const PowerStatus& status) noexcept
{
    if (!status.level) {
        return;
    }
    sample.flags.set(SampleFlag::Gauge);
    sample.gauge.charge = status.level->charge;
    sample.gauge.cell = Stored<core::mV>{status.level->voltage};
    if (status.level->service.rate) {
        sample.flags.set(SampleFlag::Rate);
        sample.gauge.rate = *status.level->service.rate;
    }
}

/// What the ADC of the charger gave.
// uses-cert: stamp GOLD 9B77-D50E-05FA-3101
void addAdc(ElectricalSample& sample, const ChargerReading& reading) noexcept
{
    if (!reading.measured) {
        return;
    }
    sample.flags.set(SampleFlag::Adc);
    sample.adc = {Stored<core::mV>{reading.measured->system},
                  Stored<core::mV>{reading.measured->input},
                  Stored<core::mA>{reading.measured->charge}};
}

/// Whether VBUS is there, and whether that was read at all.
// uses-cert: stamp GOLD 563D-3BFF-57C1-83F9
void addInput(ElectricalSample& sample, const PowerStatus& status) noexcept
{
    if (!status.reading) {
        return;
    }
    addAdc(sample, *status.reading);
    if (!status.reading->vbus) {
        return;
    }
    sample.flags.set(SampleFlag::VbusRead);
    if (*status.reading->vbus == VbusPresence::Present) {
        sample.flags.set(SampleFlag::VbusPresent);
    }
}

/// The loads of now.
// uses-cert: stamp GOLD BDDE-ADD3-EA0A-A0C3
void addLoads(ElectricalSample& sample, const Loads& loads) noexcept
{
    if (loads.analog == AnalogState::On) {
        sample.flags.set(SampleFlag::AnalogOn);
    }
    if (loads.listening == ListeningState::Listening) {
        sample.flags.set(SampleFlag::Listening);
    }
}

}  // namespace

// uses-cert: stamp GOLD B392-343A-5A1C-D471
void HistorySampler::onRound(
    const PowerStatus& status, const ChargeDecision&)
{
    ElectricalSample sample;
    addInput(sample, status);
    const UptimeMinute minute = minuteOf(clock_.now());
    if (last_ && minute <= *last_) {
        if (sample.flags.has(SampleFlag::VbusPresent)) {
            cell_.noteUsb();
        }
        return;
    }
    last_ = minute;
    addGauge(sample, status);
    addLoads(sample, loads_.loads());
    cell_.push(minute, sample);
}

}  // namespace power
