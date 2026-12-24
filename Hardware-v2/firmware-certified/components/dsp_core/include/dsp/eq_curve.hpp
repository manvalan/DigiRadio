// uses-cert: stamp-file GOLD F41D-EDC6-45F9-143E
/// @file
/// The curve of the v6 equalizer: ten bands, each with its own shape. Pure
/// values.
#pragma once

#include <array>
#include <cstdint>

#include "core/eq_stage.hpp"
#include "core/profile_ranges.hpp"
#include "dsp/headroom_rule.hpp"

namespace dsp {

/// The shape of the filter of a band.
enum class CurveBandType : std::uint8_t {
    LowShelf,
    Peak,
    HighShelf,
    HighPass,
    LowPass,
    Notch,
};

/// One band of a curve.
// uses-cert: stamp GOLD 4339-992C-1B7E-A77A
struct CurveBand {
    /// Shape of the filter.
    CurveBandType type;
    /// Centre or corner.
    core::EqFrequency frequency;
    /// How narrow it is; on a shelf, how steep.
    core::QFactor quality;
    /// How much it raises or cuts; high-pass, low-pass and notch ignore it.
    core::EqGain gain;

    /// Same band.
    [[nodiscard]] bool operator==(const CurveBand&) const noexcept = default;
};

/// The bands of a curve, one per stage of the equalizer.
using CurveBands = std::array<CurveBand, core::kEqStageCount>;

/// A whole curve.
// uses-cert: stamp GOLD 591E-AE3A-D64E-B037
class EqCurve {
public:
    /// The curve of those bands.
    // uses-cert: stamp GOLD 50DD-635B-1F24-F499
    explicit EqCurve(const CurveBands& bands) : bands_(bands) {}

    /// The band of the stage.
    [[nodiscard]] const CurveBand& band(core::EqStageIndex stage) const;

    /// All of them, from the first stage.
    // uses-cert: stamp GOLD 428D-B2F6-18B8-AB61
    [[nodiscard]] const CurveBands& bands() const { return bands_; }

    /// This curve with another band in one stage.
    [[nodiscard]] EqCurve withBand(core::EqStageIndex stage,
                                   const CurveBand& band) const;

    /// Same curve.
    [[nodiscard]] bool operator==(const EqCurve&) const noexcept = default;

private:
    CurveBands bands_;
};

/// The highest gain of a peak or shelf band, none when they all cut. Bands
/// that overlap are not summed.
[[nodiscard]] mixer::EqBoost largestBoost(const EqCurve& curve);

}  // namespace dsp
