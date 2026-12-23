// uses-cert: stamp-file GOLD 7A88-C876-B073-F319
/// @file
/// The reading of a level meter as a level below full scale.

#include "dsp/meter_level.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "dsp/meter_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 107B-BA85-4E41-B287
core::Level<core::ddBFS> meterLevel(ParamWord reading)
{
    const double share = std::fabs(static_cast<double>(reading.value()))
        / kMeterFullScaleWord;
    if (share == 0) {
        return kMeterFloor;
    }
    const auto tenths = static_cast<std::int32_t>(
        std::lround(kDeciDecibelsPerDecade * std::log10(share)));
    return std::max(core::Level<core::ddBFS>{tenths}, kMeterFloor);
}

}  // namespace dsp
