// uses-cert: stamp-file GOLD 37B3-326D-BCF2-7952
/// @file
/// Volume, mute and source as the chip holds them.

#include "dsp/audio_settings.hpp"

#include <algorithm>

#include "dsp/audio_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/volume_readback.hpp"

namespace dsp {

namespace {

/// The source a selector word names.
// uses-cert: stamp GOLD AB56-A748-0FBB-72AB
std::expected<SourceIndex, DspError> toSource(std::int32_t word)
{
    if (word < static_cast<std::int32_t>(SourceIndex::Radio)
        || word > static_cast<std::int32_t>(SourceIndex::Esp32)) {
        return std::unexpected(DspError::Unhealthy);
    }
    return static_cast<SourceIndex>(word);
}

/// True when both source mute cells hold the closed word.
// uses-cert: stamp GOLD 1C7C-2A49-8974-324B
std::expected<bool, DspError> readMuted(IAdauBus& bus)
{
    return readCellWord(bus, kSourceMuteCells.left)
        .and_then([&bus](std::int32_t left) {
            return readCellWord(bus, kSourceMuteCells.right)
                .transform([left](std::int32_t right) {
                    return left == kMuteClosed && right == kMuteClosed;
                });
        });
}

/// Adds mute and source to the volume already read.
// uses-cert: stamp GOLD C21D-121E-D52D-275E
std::expected<AudioSettings, DspError> readWith(IAdauBus& bus, double db)
{
    return readMuted(bus).and_then([&bus, db](bool muted) {
        return readCellWord(bus, kCellSourceSelectIndex)
            .and_then(toSource)
            .transform([db, muted](SourceIndex source) {
                return AudioSettings{db, muted, source};
            });
    });
}

}  // namespace

// uses-cert: stamp GOLD 31B9-37A9-73FA-5759
std::expected<AudioSettings, DspError> readAudioSettings(IAdauBus& bus)
{
    return readMasterVolume(bus).and_then(
        [&bus](const ChannelLevels& levels) {
            return readWith(
                bus, std::min(levels.leftDb, levels.rightDb));
        });
}

}  // namespace dsp
