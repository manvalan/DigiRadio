// uses-cert: stamp-file GOLD B572-2EC6-9F52-76EB
/// @file
/// Ranged levels of the enhancements.

#include "dsp/enhance_level.hpp"

#include "dsp/sound_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3C23-C018-0E7D-6730
std::expected<EnhanceLevel, DspError> EnhanceLevel::make(int percent)
{
    if (percent < 0 || percent > kEnhanceFull) {
        return std::unexpected(DspError::BadArgument);
    }
    return EnhanceLevel{percent};
}

// uses-cert: stamp GOLD D4C5-6007-D8D4-B2C4
std::expected<BassIntensity, DspError> BassIntensity::make(int percent)
{
    if (percent < 0 || percent > kBassIntensityMax) {
        return std::unexpected(DspError::BadArgument);
    }
    return BassIntensity{percent};
}

}  // namespace dsp
