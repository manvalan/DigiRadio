// uses-cert: stamp-file GOLD CD97-F9D3-B011-C97A
/// @file
/// Ranged levels of the enhancements.

#include "dsp/enhance_level.hpp"

#include "dsp/sound_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 4B4E-5D1D-D2D3-9ABD
std::expected<EnhanceLevel, DspError> EnhanceLevel::make(int percent)
{
    if (percent < 0 || percent > kEnhanceFull) {
        return std::unexpected(DspError::BadArgument);
    }
    return EnhanceLevel{percent};
}

// uses-cert: stamp GOLD E28B-FA86-E2F0-462B
std::expected<BassIntensity, DspError> BassIntensity::make(int percent)
{
    if (percent < 0 || percent > kBassIntensityMax) {
        return std::unexpected(DspError::BadArgument);
    }
    return BassIntensity{percent};
}

}  // namespace dsp
