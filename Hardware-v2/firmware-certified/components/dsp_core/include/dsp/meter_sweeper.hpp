// uses-cert: stamp-file GOLD CBD3-46C8-0043-F079
/// @file
/// Periodic measure of all meters by the task that owns the SPI bus.
#pragma once

#include <expected>
#include <optional>

#include "dsp/adau_bus.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/meter_demand.hpp"
#include "dsp/meter_sweep.hpp"

namespace dsp {

/// What the sweeper uses. All of them must outlive it.
// uses-cert: stamp GOLD 73C1-5E73-6B44-88AC
struct MeterSweeperPorts {
    /// Slave port of the chip, only read.
    IAdauBus& bus;
    /// Waits between the reads of one cell.
    IDspDelay& delay;
    /// Time of the sweeps.
    const IDspClock& clock;
    /// Whether anyone looks.
    const MeterDemand& demand;
};

/// Reads every meter and band at most once in kMeterSweepPeriod, and only
/// while they are asked for. It writes nothing. Only the DSP task may use
/// it.
// uses-cert: stamp GOLD 82C2-74BA-F998-A237
class MeterSweeper {
public:
    /// Touches nothing until a step.
    // uses-cert: stamp GOLD 29C8-4B69-914F-4467
    explicit MeterSweeper(MeterSweeperPorts ports) noexcept
        : ports_(ports) {}

    /// Sweeps when a sweep is due and asked for. A bus error ends the sweep
    /// and keeps the previous one, which then ages.
    void step();

    /// The chip is being changed: no sweep for kMeterQuietAfterCommand.
    void hold();

    /// The program is gone: drops the sweep and holds.
    void forget();

    /// The last complete sweep, if any.
    // uses-cert: stamp GOLD AF39-2601-CD6E-FDBE
    [[nodiscard]] const std::optional<MeterSweep>& latest() const noexcept
    {
        return last_;
    }

private:
    [[nodiscard]] std::expected<MeterSweep, DspError> measure() const;
    [[nodiscard]] std::expected<void, DspError> readMeters(
        MeterSweep& sweep) const;
    [[nodiscard]] std::expected<void, DspError> readBands(
        MeterSweep& sweep) const;

    MeterSweeperPorts ports_;
    BootInstant due_{};
    std::optional<MeterSweep> last_{};
};

}  // namespace dsp
