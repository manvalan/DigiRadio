// uses-cert: stamp-file GOLD 07D7-8FB3-4F44-17AF
/// @file
/// Periodic measure of all meters.

#include "dsp/meter_sweeper.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "dsp/cell_read.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/level_meter.hpp"
#include "dsp/meter_level.hpp"

namespace dsp {

namespace {

static_assert(kSweepReads % 2 == 1, "one read is the middle one");

static_assert(
    (kSweepReads - 1) * (kMeterCount + kBandCells.size())
            * std::chrono::microseconds{kSweepStep.value()}
        < kDspServicePeriod / 2,
    "the waits of a sweep must leave half of the task period");

/// The median of the reads of a band cell, spaced as those of a meter; a
/// band has no MeterId.
// uses-cert: stamp GOLD C1C4-BF69-1E45-1393
std::expected<core::Level<core::ddBFS>, DspError> bandLevel(
    const MeterSweeperPorts& ports, CellAddress cell)
{
    auto levels =
        floorLevels(std::make_index_sequence<kSweepReads>{});
    for (std::size_t done = 0; done < levels.size(); ++done) {
        if (done != 0) {
            ports.delay.wait(kSweepStep);
        }
        const auto word = readCellWord(ports.bus, addressOf(cell));
        if (!word) {
            return std::unexpected(word.error());
        }
        levels[done] = meterLevel(ParamWord{*word});
    }
    std::ranges::sort(levels);
    return levels[levels.size() / 2];
}

}  // namespace

// uses-cert: stamp GOLD 1557-2186-516C-D93A
void MeterSweeper::step()
{
    const BootInstant now = ports_.clock.now();
    if (now < due_ || !ports_.demand.fresh(now)) {
        return;
    }
    due_ = now.after(kMeterSweepPeriod);
    if (const auto sweep = measure()) {
        last_ = *sweep;
    }
}

// uses-cert: stamp GOLD 3206-0024-5B9E-CE96
void MeterSweeper::hold()
{
    due_ = std::max(due_, ports_.clock.now().after(kMeterQuietAfterCommand));
}

// uses-cert: stamp GOLD A0BF-B57A-3788-27A9
void MeterSweeper::forget()
{
    last_.reset();
    hold();
}

/// A complete sweep, timed.
// uses-cert: stamp GOLD 3A87-8E5A-B91A-C6B6
std::expected<MeterSweep, DspError> MeterSweeper::measure() const
{
    MeterSweep sweep{.at = ports_.clock.now()};
    return readMeters(sweep)
        .and_then([this, &sweep] { return readBands(sweep); })
        .transform([this, &sweep] {
            sweep.took = ports_.clock.now().since(sweep.at);
            return sweep;
        });
}

// uses-cert: stamp GOLD 187F-611B-9A5F-DC8A
std::expected<void, DspError> MeterSweeper::readMeters(
    MeterSweep& sweep) const
{
    LevelMeter meter{ports_.bus, ports_.delay};
    for (std::size_t index = 0; index < sweep.meters.size(); ++index) {
        const auto level =
            meter.read(static_cast<MeterId>(index), kSweepSpread);
        if (!level) {
            return std::unexpected(level.error());
        }
        sweep.meters[index] = *level;
    }
    return {};
}

// uses-cert: stamp GOLD 78E1-9C90-236E-E070
std::expected<void, DspError> MeterSweeper::readBands(
    MeterSweep& sweep) const
{
    for (std::size_t index = 0; index < sweep.bands.size(); ++index) {
        const auto level = bandLevel(ports_, kBandCells[index]);
        if (!level) {
            return std::unexpected(level.error());
        }
        sweep.bands[index] = *level;
    }
    return {};
}

}  // namespace dsp
