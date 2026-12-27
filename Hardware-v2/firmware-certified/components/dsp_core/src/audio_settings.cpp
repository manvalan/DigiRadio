// uses-cert: stamp-file GOLD AE33-2ABE-FB09-319A
/// @file
/// Volume, mute and source as the chip holds them.

#include "dsp/audio_settings.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>

#include "dsp/audio_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/gain_glide.hpp"
#include "dsp/mix_scene_constants.hpp"
#include "dsp/strip_writer_constants.hpp"
#include "dsp/volume_readback.hpp"

namespace dsp {

namespace {

/// The source of each input strip, in the order of MixerInput.
constexpr std::array<SourceIndex, kMixerStripCount> kInputSources{
    SourceIndex::Radio, SourceIndex::Bluetooth, SourceIndex::Esp32};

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

/// The input open the widest, judged by its left cell; none when all are
/// closed.
// uses-cert: stamp GOLD F70A-2A90-86EF-FF93
std::expected<std::optional<SourceIndex>, DspError> widestInput(
    IAdauBus& bus, std::int32_t closed)
{
    std::optional<SourceIndex> heard;
    std::int32_t widest = closed;
    for (std::size_t input = 0; input < kInputSources.size(); ++input) {
        const auto word =
            readCellWord(bus, mixer::kInputVolumeCells.at(input).left);
        if (!word) {
            return std::unexpected(word.error());
        }
        if (*word > widest) {
            widest = *word;
            heard = kInputSources.at(input);
        }
    }
    return heard;
}

/// The beep while its gate is open, else the input heard.
// uses-cert: stamp GOLD 698D-C4CD-8EFB-59AF
std::expected<std::optional<SourceIndex>, DspError> readSource(
    IAdauBus& bus)
{
    return readCellWord(bus, v6::kCellBeepPressed)
        .and_then([&bus](std::int32_t gate) -> std::expected<
                      std::optional<SourceIndex>, DspError> {
            if (gate == kBeepOn) {
                return SourceIndex::Beep;
            }
            return mixer::levelWord(mixer::kClosedLevel)
                .and_then([&bus](ParamWord closed) {
                    return widestInput(bus, closed.value());
                });
        });
}

/// Adds mute and source to the volume already read.
// uses-cert: stamp GOLD D414-EA54-14EB-EC91
std::expected<AudioSettings, DspError> readWith(IAdauBus& bus, double db)
{
    return readMuted(bus).and_then([&bus, db](bool muted) {
        return readSource(bus).transform(
            [db, muted](std::optional<SourceIndex> source) {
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
