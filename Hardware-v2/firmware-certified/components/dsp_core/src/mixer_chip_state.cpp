// uses-cert: stamp-file GOLD 37F9-6113-A028-D6D7
/// @file
/// The mixer cells of the chip.

#include "dsp/mixer_chip_state.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "core/profile_ranges.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

namespace {

/// The gain a trim word stands for, held within the range of a trim.
// uses-cert: stamp GOLD C962-2F99-35B9-AFC0
std::expected<TrimGain, DspError> gainOf(std::int32_t word)
{
    using Tenth = core::ddB::Scale;
    const double lowest = static_cast<double>(
        core::TrimGainRange::kMin.value()) * Tenth::num / Tenth::den;
    const double highest = static_cast<double>(
        core::TrimGainRange::kMax.value()) * Tenth::num / Tenth::den;
    const double linear = fromFixed824(word);
    if (linear <= 0) {
        return TrimGain::make(lowest);
    }
    const double db =
        std::round(kDbDivisor * std::log10(linear) * kReadStepsPerDb)
        / kReadStepsPerDb;
    return TrimGain::make(std::clamp(db, lowest, highest));
}

/// The gain of one trimmed input.
// uses-cert: stamp GOLD 048B-DEFD-91C3-F956
std::expected<TrimGain, DspError> readTrim(IAdauBus& bus, TrimInput input)
{
    const auto& cells = kTrimCells[static_cast<std::size_t>(input)];
    return readCellWord(bus, addressOf(cells.front())).and_then(gainOf);
}

/// Muted only with both cells of the output mute closed.
// uses-cert: stamp GOLD 5A3A-58FD-E509-F2DB
std::expected<MuteState, DspError> readOutputMute(IAdauBus& bus)
{
    return readCellWord(bus, kOutputMuteCells.left)
        .and_then([&bus](std::int32_t left) {
            return readCellWord(bus, kOutputMuteCells.right)
                .transform([left](std::int32_t right) {
                    return left == kMuteClosed && right == kMuteClosed
                        ? MuteState::Muted
                        : MuteState::Passing;
                });
        });
}

}  // namespace

// uses-cert: stamp GOLD 4B1F-3F6A-C77D-525F
std::expected<MixerChipState, DspError> readMixerChipState(IAdauBus& bus)
{
    const TrimGain unity = *TrimGain::make(0);
    std::array<TrimGain, kMixerStripCount> trims{unity, unity, unity};
    for (const TrimInput input :
         {TrimInput::Radio, TrimInput::Bluetooth, TrimInput::Esp32}) {
        const auto gain = readTrim(bus, input);
        if (!gain) {
            return std::unexpected(gain.error());
        }
        trims[static_cast<std::size_t>(input)] = *gain;
    }
    return readOutputMute(bus).transform([&trims](MuteState mute) {
        return MixerChipState{trims, mute};
    });
}

}  // namespace dsp
