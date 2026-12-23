// uses-cert: stamp-file GOLD 5169-2D34-1F49-5D9C
/// @file
/// Measure of one level meter of the running program.

#include "dsp/level_meter.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

#include "dsp/cell_read.hpp"
#include "dsp/meter_level.hpp"

namespace dsp {

namespace {

/// The middle value, or the mean of the two middle ones; sorts the levels.
// uses-cert: stamp GOLD 673C-F011-49E0-FC10
core::Level<core::ddBFS> medianOf(std::span<core::Level<core::ddBFS>> levels)
{
    std::ranges::sort(levels);
    const auto upper = levels[levels.size() / 2];
    const auto lower = levels[(levels.size() - 1) / 2];
    return core::Level<core::ddBFS>{(lower.value() + upper.value()) / 2};
}

}  // namespace

// uses-cert: stamp GOLD 8878-8958-D8D8-6CE1
std::expected<core::Level<core::ddBFS>, DspError> LevelMeter::read(
    MeterId meter, PhaseSpread spread)
{
    std::vector<core::Level<core::ddBFS>> levels;
    const std::size_t count = spread.reads.value();
    for (std::size_t done = 0; done < count; ++done) {
        if (done != 0) {
            delay_.wait(spread.step);
        }
        const auto level = readOnce(meter);
        if (!level) {
            return std::unexpected(level.error());
        }
        levels.push_back(*level);
    }
    return medianOf(levels);
}

/// The level of the word the meter cell holds now.
// uses-cert: stamp GOLD E2CF-6EFA-92FB-B42F
std::expected<core::Level<core::ddBFS>, DspError> LevelMeter::readOnce(
    MeterId meter) const
{
    return readCellWord(bus_, addressOf(meterCell(meter)))
        .transform(
            [](std::int32_t word) { return meterLevel(ParamWord{word}); });
}

}  // namespace dsp
