// uses-cert: stamp-file GOLD 4708-4329-20A3-5553
/// @file
/// Validated band and stage of the parametric EQ.

#include "dsp/eq_settings.hpp"

#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/eq_constants.hpp"

namespace dsp {

namespace {

/// True inside the closed range; false for NaN.
// uses-cert: stamp GOLD A0CF-7508-82DD-761F
bool within(double value, double lowest, double highest)
{
    return value >= lowest && value <= highest;
}

}  // namespace

// uses-cert: stamp GOLD 73D4-4CAC-0304-E8AE
std::expected<EqBandSetting, DspError> EqBandSetting::make(
    double centerHz, double q, double gainDb)
{
    if (!within(centerHz, kEqMinHz, kEqMaxHz)
        || centerHz >= kEqSampleRateHz / 2 || !within(q, kEqMinQ, kEqMaxQ)
        || !within(gainDb, kEqMinGainDb, kEqMaxGainDb)) {
        return std::unexpected(DspError::BadArgument);
    }
    return EqBandSetting{centerHz, q, gainDb};
}

// uses-cert: stamp GOLD 40D2-0123-CB95-DF7E
std::expected<EqStage, DspError> EqStage::make(std::size_t index)
{
    if (index >= kEqStageCount) {
        return std::unexpected(DspError::BadArgument);
    }
    return EqStage{index};
}

// uses-cert: stamp GOLD F1C6-103F-F20B-C03C
bool EqStage::locked() const noexcept
{
    return index_ == kEqLockedStage;
}

}  // namespace dsp
