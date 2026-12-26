// uses-cert: stamp-file GOLD 3A1A-C46B-07B4-CB1A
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

}  // namespace dsp
