// uses-cert: stamp-file GOLD D415-9B96-6D85-E063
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
// uses-cert: stamp GOLD 9354-B574-3B05-B225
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

// uses-cert: stamp GOLD 7312-4235-63C9-9410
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

// uses-cert: stamp GOLD F5C0-4329-EAD9-4D89
void MeterSweeper::hold()
{
    due_ = std::max(due_, ports_.clock.now().after(kMeterQuietAfterCommand));
}

// uses-cert: stamp GOLD 1000-47F9-EDC5-14CC
void MeterSweeper::forget()
{
    last_.reset();
    hold();
}

/// A complete sweep, timed.
// uses-cert: stamp GOLD 1883-02E6-2228-B11E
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

// uses-cert: stamp GOLD BF71-412C-5375-DC76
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

// uses-cert: stamp GOLD 7ED9-2A0D-597B-5F35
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
