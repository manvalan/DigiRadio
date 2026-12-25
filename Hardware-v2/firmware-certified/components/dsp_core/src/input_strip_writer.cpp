// uses-cert: stamp-file GOLD 2016-4593-25F9-633B
/// @file
/// Writes the input strips of the v6 mixer and the headroom of their sum.

#include "dsp/input_strip_writer.hpp"

#include <array>
#include <cstddef>

#include "dsp/cell_pair.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

// uses-cert: stamp GOLD 7FCC-4868-C9FE-BB29
GainLane InputStripWriter::lane(
    MixerInput input, ChannelGain from, ChannelGain to)
{
    return {kInputVolumeCells[static_cast<std::size_t>(input)], from, to};
}

// uses-cert: stamp GOLD 2F33-357B-EDE6-343A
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

// uses-cert: stamp GOLD F3F3-0850-567F-9733
std::expected<void, DspError> InputStripWriter::level(
    MixerInput input, ChannelGain from, ChannelGain to)
{
    std::array lanes{lane(input, from, to)};
    return glide(lanes);
}

// uses-cert: stamp GOLD 0937-5FFC-D0D2-AFAE
std::expected<void, DspError> InputStripWriter::mute(
    MixerInput input, MuteState state)
{
    return writeMute(writer_, delay_,
        kInputMuteCells[static_cast<std::size_t>(input)], state);
}

// uses-cert: stamp GOLD AB4E-FBE3-DD19-950F
std::expected<void, DspError> InputStripWriter::headroom(Headroom room)
{
    return levelWord(room.value()).and_then([this](ParamWord word) {
        return writePair(writer_, kHeadroomCells, word);
    });
}

// uses-cert: stamp GOLD 364F-4BDE-9EF3-825A
std::expected<void, DspError> InputStripWriter::glide(
    std::span<GainLane> lanes)
{
    return glide_.run(lanes);
}

// uses-cert: stamp GOLD ED69-BC24-205E-7535
std::expected<void, DspError> InputStripWriter::recover(
    std::span<GainLane> lanes)
{
    return glide_.run(lanes, kStripRecoveryStep);
}

}  // namespace dsp::mixer
