// uses-cert: stamp-file GOLD FE1D-F0AA-1941-28D6
/// @file
/// Gains of v6 strips that move together in small steps.

#include "dsp/gain_glide.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "dsp/cell_pair.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

namespace {

/// Tenths of a dB from the held gain of a lane to its target.
// uses-cert: stamp GOLD 22F8-9070-63C9-6232
std::int32_t wayOf(const GainLane& lane)
{
    return lane.target.value().value() - lane.held.value().value();
}

/// The steps the longest way asks, at least one.
// uses-cert: stamp GOLD 6729-5D69-939B-02C6
std::int32_t stepsOf(
    std::span<const GainLane> lanes, core::Level<core::ddB> largest)
{
    const std::int32_t size = largest.value();
    std::int32_t steps = 1;
    for (const GainLane& lane : lanes) {
        const std::int32_t way = std::abs(wayOf(lane));
        steps = std::max(steps, (way + size - 1) / size);
    }
    return steps;
}

/// The gain of the next step of a lane with that many steps left.
// uses-cert: stamp GOLD 43DC-F00C-E975-7512
ChannelGain nextOf(const GainLane& lane, std::int32_t left)
{
    const std::int32_t now = lane.held.value().value();
    const core::Level<core::ddB> next{now + wayOf(lane) / left};
    return ChannelGain::make(next).value_or(lane.target);
}

/// Writes one step of every lane and records it once all are written.
// uses-cert: stamp GOLD F52E-95F4-EA5A-7B4D
std::expected<void, DspError> writeStep(SafeloadWriter& writer,
    std::span<GainLane> lanes, std::int32_t left)
{
    for (const GainLane& lane : lanes) {
        const auto done = levelWord(nextOf(lane, left).value())
            .and_then([&writer, &lane](ParamWord word) {
                return writePair(writer, lane.cells, word);
            });
        if (!done) {
            return done;
        }
    }
    for (GainLane& lane : lanes) {
        lane.held = nextOf(lane, left);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 1D46-2895-1D78-D95E
std::expected<ParamWord, DspError> levelWord(core::Level<core::ddB> level)
{
    return gainDbToFixed824(level.value() / kTenthsPerDecibel)
        .transform([](std::int32_t word) { return ParamWord{word}; });
}

// uses-cert: stamp GOLD FEF6-1B7A-20F3-AB47
std::expected<void, DspError> GainGlide::run(std::span<GainLane> lanes)
{
    return run(lanes, kStripGainStep);
}

// uses-cert: stamp GOLD 0E2E-7F8E-6FF7-6D93
std::expected<void, DspError> GainGlide::run(
    std::span<GainLane> lanes, core::Level<core::ddB> largest)
{
    for (std::int32_t left = stepsOf(lanes, largest); left > 0; --left) {
        const auto done = writeStep(writer_, lanes, left);
        if (!done) {
            return done;
        }
        if (left > 1) {
            delay_.waitMs(kStripStepWaitMs);
        }
    }
    return {};
}

}  // namespace dsp::mixer
