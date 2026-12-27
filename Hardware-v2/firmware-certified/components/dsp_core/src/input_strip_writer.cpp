// uses-cert: stamp-file GOLD 9FB6-63F4-51A7-E825
/// @file
/// Writes the input strips of the v6 mixer and the headroom of their sum.

#include "dsp/input_strip_writer.hpp"

#include <array>
#include <cstddef>

#include "dsp/cell_pair.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

// uses-cert: stamp GOLD 9BF1-593F-B882-31E2
GainLane InputStripWriter::lane(
    MixerInput input, ChannelGain from, ChannelGain to)
{
    return {kInputVolumeCells[static_cast<std::size_t>(input)], from, to};
}

// uses-cert: stamp GOLD 3638-49B4-DE92-FE07
std::expected<void, DspError> InputStripWriter::write(MixerInput input,
    const InputStrip& held, const InputStrip& wanted)
{
    if (wanted.mute == MuteState::Muted) {
        return mute(input, wanted.mute).and_then([this, input, &held, &wanted] {
            return level(input, held.level, wanted.level)
                .transform_error(causeOf);
        });
    }
    return level(input, held.level, wanted.level)
        .transform_error(causeOf)
        .and_then([this, input, &wanted] {
            return mute(input, wanted.mute);
        });
}

// uses-cert: stamp GOLD 18EE-0BBF-BBE3-BC81
std::expected<void, GlideFailure> InputStripWriter::level(
    MixerInput input, ChannelGain from, ChannelGain to)
{
    std::array lanes{lane(input, from, to)};
    return glide_.run(lanes);
}

// uses-cert: stamp GOLD F7AE-BD55-F93D-2E7E
std::expected<void, DspError> InputStripWriter::mute(
    MixerInput input, MuteState state)
{
    return writeMute(writer_, delay_,
        kInputMuteCells[static_cast<std::size_t>(input)], state);
}

// uses-cert: stamp GOLD 337B-32E5-1E8D-F3CF
std::expected<void, DspError> InputStripWriter::headroom(Headroom room)
{
    return levelWord(room.value()).and_then([this](ParamWord word) {
        return writePair(writer_, kHeadroomCells, word);
    });
}

// uses-cert: stamp GOLD F6AB-BBCD-20F7-4ABB
std::expected<void, DspError> InputStripWriter::glide(
    std::span<GainLane> lanes)
{
    return glide_.run(lanes).transform_error(causeOf);
}

}  // namespace dsp::mixer
