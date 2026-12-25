// uses-cert: stamp-file GOLD C5F8-3810-DF0D-A9A6
/// @file
/// The correction of one output: as many stages as that output has in the
/// program. Pure values.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <span>

#include "core/bounded.hpp"
#include "dsp/biquad_coeffs.hpp"
#include "dsp/correction_constants.hpp"
#include "dsp/mixer_types.hpp"

namespace dsp {

/// How many stages an output may have.
// uses-cert: stamp GOLD D535-44BB-67A8-2731
struct CorrectionCountRange {
    static constexpr std::uint8_t kMin = kLineCorrectionStages;
    static constexpr std::uint8_t kMax = kSpeakerCorrectionStages;
};

/// Where a stage may be in a correction.
// uses-cert: stamp GOLD F1EE-F41C-2579-B171
struct CorrectionIndexRange {
    static constexpr std::uint8_t kMin = 0;
    static constexpr std::uint8_t kMax = kSpeakerCorrectionStages - 1;
};

/// Number of stages of the correction of an output.
using CorrectionStageCount =
    core::Bounded<std::uint8_t, CorrectionCountRange>;

/// A stage of a correction, from the first.
using CorrectionStageIndex =
    core::Bounded<std::uint8_t, CorrectionIndexRange>;

/// Why a correction, or one of its stages, is refused.
enum class CorrectionError : std::uint8_t {
    /// More stages than the output has.
    TooManyStages,
    /// The output has no stage there.
    NoSuchStage,
};

/// The stages the program gives to the correction of that output.
[[nodiscard]] CorrectionStageCount correctionStages(MixerOutput output);

/// The correction of one output. It never holds more stages than the output
/// has: those not given, and the room beyond the output's, pass through.
// uses-cert: stamp GOLD 02C6-86B3-9024-9302
class SpeakerCorrection {
public:
    /// The correction of the output with those stages, from the first one.
    [[nodiscard]] static std::expected<SpeakerCorrection, CorrectionError>
    make(MixerOutput output, std::span<const BiquadCoeffs> stages);

    /// No correction: every stage passes through. The factory default.
    // uses-cert: stamp GOLD 1546-EF31-6968-A750
    [[nodiscard]] static SpeakerCorrection flat(MixerOutput output)
    {
        return SpeakerCorrection(output);
    }

    /// The output it corrects.
    // uses-cert: stamp GOLD 3A36-4F8B-26FF-5FD4
    [[nodiscard]] MixerOutput output() const { return output_; }

    /// The stages of that output.
    // uses-cert: stamp GOLD 4E4B-A2BE-C361-3B43
    [[nodiscard]] CorrectionStageCount stageCount() const
    {
        return correctionStages(output_);
    }

    /// The words of one stage; NoSuchStage beyond the count.
    [[nodiscard]] std::expected<BiquadCoeffs, CorrectionError> stage(
        CorrectionStageIndex index) const;

    /// Same output with the same stages.
    [[nodiscard]] bool operator==(const SpeakerCorrection&) const noexcept =
        default;

private:
    // uses-cert: stamp GOLD 5D60-CDAB-34CA-0CCB
    explicit SpeakerCorrection(MixerOutput output) : output_(output) {}

    MixerOutput output_;
    std::array<BiquadCoeffs, kMaxCorrectionStages> stages_{};
};

}  // namespace dsp
