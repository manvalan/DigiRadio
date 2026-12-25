// uses-cert: stamp-file GOLD 41DB-2E02-0EA0-01E4
/// @file
/// The mixer as published.

#include "dsp/mixer_chip_state.hpp"

#include "dsp/audio_constants.hpp"
#include "dsp/cell_read.hpp"

namespace dsp {

namespace {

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

// uses-cert: stamp GOLD 7763-5285-0D16-9FE3
std::expected<MixerChipState, DspError> readMixerChipState(
    IAdauBus& bus, const std::array<TrimGain, kMixerStripCount>& levels)
{
    return readOutputMute(bus).transform([&levels](MuteState mute) {
        return MixerChipState{levels, mute};
    });
}

}  // namespace dsp
