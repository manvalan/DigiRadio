// uses-cert: stamp-file GOLD 9EB3-C23C-9A91-DD49
/// @file
/// Writes the input strips of the v6 mixer and the headroom of their sum.

#include "dsp/input_strip_writer.hpp"

#include <array>
#include <cstddef>

#include "dsp/cell_pair.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

// uses-cert: stamp GOLD 0E15-6C79-077F-CBEF
GainLane InputStripWriter::lane(
    MixerInput input, ChannelGain from, ChannelGain to)
{
    return {kInputVolumeCells[static_cast<std::size_t>(input)], from, to};
}

// uses-cert: stamp GOLD 3484-C951-9C1F-ED01
std::expected<void, DspError> InputStripWriter::write(MixerInput input,
    const InputStrip& held, const InputStrip& wanted)
{
    if (wanted.mute == MuteState::Muted) {
        return mute(input, wanted.mute).and_then([this, input, &held, &wanted] {
            return level(input, held.level, wanted.level);
        });
    }
    return level(input, held.level, wanted.level)
        .and_then([this, input, &wanted] {
            return mute(input, wanted.mute);
        });
}

// uses-cert: stamp GOLD 5F0D-50FD-E783-059B
std::expected<void, DspError> InputStripWriter::level(
    MixerInput input, ChannelGain from, ChannelGain to)
{
    std::array lanes{lane(input, from, to)};
    return glide(lanes);
}

// uses-cert: stamp GOLD 5E04-AEC8-F1E5-958C
std::expected<void, DspError> InputStripWriter::mute(
    MixerInput input, MuteState state)
{
    return writeMute(writer_, delay_,
        kInputMuteCells[static_cast<std::size_t>(input)], state);
}

// uses-cert: stamp GOLD 11A3-D78C-B988-F165
std::expected<void, DspError> InputStripWriter::headroom(Headroom room)
{
    return levelWord(room.value()).and_then([this](ParamWord word) {
        return writePair(writer_, kHeadroomCells, word);
    });
}

// uses-cert: stamp GOLD D64F-C7FE-9167-E501
std::expected<void, DspError> InputStripWriter::glide(
    std::span<GainLane> lanes)
{
    return glide_.run(lanes).transform_error(causeOf);
}

}  // namespace dsp::mixer
