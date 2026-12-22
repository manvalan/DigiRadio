// uses-cert: stamp-file GOLD 6EAE-088C-AEDD-C2A0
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
// uses-cert: stamp GOLD 5A97-0277-2028-5359
std::expected<SourceIndex, DspError> toSource(std::int32_t word)
{
    if (word < static_cast<std::int32_t>(SourceIndex::Radio)
        || word > static_cast<std::int32_t>(SourceIndex::Esp32)) {
        return std::unexpected(DspError::Unhealthy);
    }
    return static_cast<SourceIndex>(word);
}

/// True when both source mute cells hold the closed word.
// uses-cert: stamp GOLD 3492-1138-E346-90FA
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
// uses-cert: stamp GOLD 3DE4-FC04-FDD7-F151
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

// uses-cert: stamp GOLD 3D98-BACB-A42F-B58B
std::expected<AudioSettings, DspError> readAudioSettings(IAdauBus& bus)
{
    return readMasterVolume(bus).and_then(
        [&bus](const ChannelLevels& levels) {
            return readWith(
                bus, std::min(levels.leftDb, levels.rightDb));
        });
}

}  // namespace dsp
