// uses-cert: stamp-file GOLD C75D-0F33-1ACA-C2CB
/// @file
/// Statuses, fake clock and loads shared by the tests of the history and of
/// the electrical route.
#pragma once

#include <cstdint>

#include "core/monotonic_clock.hpp"
#include "electrical_test_constants.hpp"
#include "instant_at.hpp"
#include "power/history_cell.hpp"
#include "power/history_sampler.hpp"
#include "power/loads_view.hpp"
#include "power/power_status.hpp"

namespace power_test {

/// The status with a gauge at this SOC, CRATE and a charger; VBUS as given.
// uses-cert: stamp GOLD E28A-7983-86B0-C3C2
inline power::PowerStatus statusAt(
    std::uint16_t soc, power::VbusPresence vbus)
{
    power::PowerStatus status;
    status.gauge = power::GaugePresence::Present;
    status.level = power::BatteryLevel{
        core::Voltage<core::mV>{kCellMv}, power::StateOfCharge{soc}};
    status.level->service.rate = power::ChargeRate{kDrainRate};
    status.reading = power::ChargerReading{
        .status = {power::ChargePhase::NotCharging,
                   power::InputPower::NotGood, {}},
        .vbus = vbus,
        .measured = power::ChargerMeasurements{
            core::Voltage<core::mV>{kBatteryAdcMv},
            core::Voltage<core::mV>{kSystemMv},
            core::Voltage<core::mV>{kInputMv},
            core::Current<core::mA>{0}}};
    return status;
}

/// On battery only at this SOC.
// uses-cert: stamp GOLD 0AA8-DFE4-9A7F-5615
inline power::PowerStatus onBattery(std::uint16_t soc)
{
    return statusAt(soc, power::VbusPresence::Absent);
}

/// With the input there at this SOC.
// uses-cert: stamp GOLD E82F-74A5-83B6-4655
inline power::PowerStatus onUsb(std::uint16_t soc)
{
    return statusAt(soc, power::VbusPresence::Present);
}

/// A clock that reads what the test sets.
// uses-cert: stamp GOLD B3CA-E6EA-590F-F94D
class SettableClock final : public core::IMonotonicClock {
public:
    /// Milliseconds since the boot.
    std::int64_t ms{0};

    /// The set instant.
    // uses-cert: stamp GOLD AD9C-B12C-706E-4621
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return test_time::at(core::Delay<core::ms>{ms});
    }
};

/// Loads that are what the test sets.
// uses-cert: stamp GOLD 8CDB-E132-8525-13F5
class SettableLoads final : public power::ILoadsView {
public:
    /// The loads to give.
    power::Loads now{power::AnalogState::Off, power::ListeningState::Off};

    /// The set loads.
    // uses-cert: stamp GOLD 12E5-DAF6-8D19-8E76
    [[nodiscard]] power::Loads loads() const override { return now; }
};

/// A sampler over a history, a clock and loads of the test.
// uses-cert: stamp GOLD 91AF-F80A-382C-055C
struct SamplerRig {
    /// The history.
    power::HistoryCell cell;
    /// The clock.
    SettableClock clock;
    /// The loads.
    SettableLoads loads;
    /// The status of the next round.
    power::PowerStatus status;
    /// The sampler.
    power::HistorySampler sampler{cell, clock, loads};

    /// Tells the sampler a round at this uptime.
    // uses-cert: stamp GOLD B02A-B11A-F145-D127
    void roundAt(std::int64_t uptimeMs)
    {
        clock.ms = uptimeMs;
        sampler.onRound(status, {});
    }

    /// Samples kept.
    // uses-cert: stamp GOLD B2DD-FD72-F076-4CA2
    [[nodiscard]] std::size_t size() const
    {
        return cell.read([](const power::ElectricalHistory& history) {
            return history.size();
        });
    }
};

}  // namespace power_test
