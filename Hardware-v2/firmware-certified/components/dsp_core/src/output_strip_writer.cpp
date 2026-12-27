// uses-cert: stamp-file GOLD 9572-F740-7881-0A1C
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

/// A failure that came no measurable way.
// uses-cert: stamp GOLD A610-2777-0AF8-9696
LevelFailure unreached(DspError cause)
{
    return {cause, std::nullopt};
}

}  // namespace

// uses-cert: stamp GOLD DB12-E6AA-B425-01EA
std::expected<void, LevelFailure> OutputStripWriter::level(
    MixerOutput output, ChannelGain from, ChannelGain to)
{
    if (output != MixerOutput::BtSpeaker) {
        std::array lanes{GainLane{
            kOutputVolumeCells[static_cast<std::size_t>(output)], from, to}};
        return glide_.run(lanes).transform_error(
            [](const GlideFailure& failure) {
                return LevelFailure{failure.cause, failure.reached};
            });
    }
    const auto volume = core::VolumeLevel::make(to.value());
    if (!volume) {
        return std::unexpected(unreached(DspError::BadArgument));
    }
    return ports_.speaker.set(*volume).transform_error(unreached);
}

// uses-cert: stamp GOLD 99D1-CE9F-0E29-A668
std::expected<void, DspError> OutputStripWriter::mute(
    MixerOutput output, MuteState state)
{
    return writeMute(ports_.writer, ports_.delay,
        kOutputMuteCellsV6[static_cast<std::size_t>(output)], state);
}

// uses-cert: stamp GOLD E1B6-C9C6-5BFD-B2CA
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
