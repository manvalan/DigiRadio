// uses-cert: stamp-file GOLD D8A9-D9A0-FBBC-0315
/// @file
/// Validated band and stage of the parametric EQ.

#include "dsp/eq_settings.hpp"

#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/eq_constants.hpp"

namespace dsp {

namespace {

/// True inside the closed range; false for NaN.
// uses-cert: stamp GOLD 3D4C-DD95-0147-93B9
bool within(double value, double lowest, double highest)
{
    return value >= lowest && value <= highest;
}

}  // namespace

// uses-cert: stamp GOLD 3A01-A69B-5178-F904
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

// uses-cert: stamp GOLD AD17-2F3E-7D39-16B4
std::expected<EqStage, DspError> EqStage::make(std::size_t index)
{
    if (index >= v6::kEqStageCount) {
        return std::unexpected(DspError::BadArgument);
    }
    return EqStage{index};
}

// uses-cert: stamp GOLD 11FB-144A-FD9F-54F6
bool EqStage::locked() const noexcept
{
    return index_ == kEqLockedStage;
}

}  // namespace dsp
