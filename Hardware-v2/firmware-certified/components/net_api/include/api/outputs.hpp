// uses-cert: stamp-file GOLD B1A6-EA16-F355-8C93
/// @file
/// Port through which the HTTP layer reaches what one output of the v6
/// program has of its own: power, correction and delay.
#pragma once

#include <array>
#include <chrono>
#include <expected>
#include <optional>

#include "api/sound_refusals.hpp"
#include "dsp/correction_constants.hpp"
#include "dsp/imported_biquad.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/sound_values.hpp"
#include "dsp/speaker_correction.hpp"

namespace api {

/// The stages of a correction in the text-book form they were given in; the
/// stages of an output are the first ones.
using ImportedStages =
    std::array<dsp::ImportedBiquad, dsp::kMaxCorrectionStages>;

/// One output as it is now.
// uses-cert: stamp GOLD D3EC-7215-A6EE-A2CA
struct OutputView {
    /// Which one.
    dsp::MixerOutput output;
    /// Whether it is powered.
    dsp::mixer::OutputPower power;
    /// Its correction, as the adapter keeps it: the words of the program
    /// are not turned back into numbers.
    ImportedStages correction;
    /// The delay of the optical output; not shown for the others.
    std::chrono::milliseconds delay;
};

/// A correction that was accepted: the words to write and the numbers to
/// keep for reading it back.
// uses-cert: stamp GOLD B73F-6067-5FCB-6DDC
struct CorrectionRequest {
    /// The words of the stages.
    dsp::SpeakerCorrection words;
    /// The numbers as given; stages not given pass through.
    ImportedStages imported;
};

/// What one request asks of an output; at least one is there.
// uses-cert: stamp GOLD 42AE-B502-BA70-5260
struct OutputChange {
    /// Switch it on or off.
    std::optional<dsp::mixer::OutputPower> power;
    /// Replace its correction.
    std::optional<CorrectionRequest> correction;
    /// Delay the optical output.
    std::optional<dsp::ToslinkDelay> delay;
};

/// The outputs. No call switches the analog supply on, every call answers
/// within kPortReplyTimeoutMs and a refused one changes nothing.
// uses-cert: stamp GOLD FC5B-CF90-2A24-D6AB
class IOutputs {
public:
    /// Lets the concrete port release its resources.
    virtual ~IOutputs() = default;

    /// The output now. It always answers and changes nothing.
    [[nodiscard]] virtual OutputView view(dsp::MixerOutput output) const = 0;

    /// Makes all of the change or none.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> apply(
        dsp::MixerOutput output, const OutputChange& change) = 0;
};

}  // namespace api
