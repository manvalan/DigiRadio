// uses-cert: stamp-file GOLD E544-4739-30D9-2572
/// @file
/// Writes the output strips of the v6 mixer.

#include "dsp/output_strip_writer.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_pair.hpp"
#include "dsp/safeload.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

namespace {

/// The words of the matrix, in the order of its cells.
// uses-cert: stamp GOLD 4DDE-9AB8-7FFE-90E7
std::array<std::int32_t, v6::kShippedOutMatrixBluetooth.size()> matrixWords(
    const StereoCross& cross)
{
    return {crossWord(cross.leftToLeft).value(),
            crossWord(cross.rightToLeft).value(),
            crossWord(cross.leftToRight).value(),
            crossWord(cross.rightToRight).value()};
}

}  // namespace

// uses-cert: stamp GOLD 2943-44FA-F884-7BA7
std::expected<void, DspError> OutputStripWriter::level(
    MixerOutput output, ChannelGain from, ChannelGain to)
{
    if (output != MixerOutput::BtSpeaker) {
        std::array lanes{GainLane{
            kOutputVolumeCells[static_cast<std::size_t>(output)], from, to}};
        return glide_.run(lanes).transform_error(causeOf);
    }
    const auto volume = core::VolumeLevel::make(to.value());
    if (!volume) {
        return std::unexpected(DspError::BadArgument);
    }
    return ports_.speaker.set(*volume);
}

// uses-cert: stamp GOLD A60C-D02E-755F-71AD
std::expected<void, DspError> OutputStripWriter::mute(
    MixerOutput output, MuteState state)
{
    return writeMute(ports_.writer, ports_.delay,
        kOutputMuteCellsV6[static_cast<std::size_t>(output)], state);
}

// uses-cert: stamp GOLD 5B48-54AA-BA9C-B29F
std::expected<void, DspError> OutputStripWriter::routing(
    MixerOutput output, const StereoCross& cross)
{
    const auto first =
        addressOf(kOutputMatrixCells[static_cast<std::size_t>(output)]);
    const auto words = matrixWords(cross);
    return planSafeload(first, words).and_then(
        [this](const SafeloadPlan& plan) {
            return ports_.writer.apply(plan);
        });
}

}  // namespace dsp::mixer
