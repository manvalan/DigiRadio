// uses-cert: stamp-file GOLD 9104-6896-15DA-EF52
/// @file
/// Signed 8.24 fixed point of the ADAU1452 parameter cells.

#include "dsp/fixed_point.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace dsp {

// uses-cert: stamp GOLD 05BF-9F7F-418D-9F71
std::expected<std::int32_t, DspError> toFixed824(double linear)
{
    if (!std::isfinite(linear)) {
        return std::unexpected(DspError::BadArgument);
    }
    using Word = std::numeric_limits<std::int32_t>;
    const double scaled = std::round(std::ldexp(linear, kFixedFractionBits));
    return static_cast<std::int32_t>(
        std::clamp(scaled, static_cast<double>(Word::min()),
                   static_cast<double>(Word::max())));
}

// uses-cert: stamp GOLD 639F-855A-547F-EE75
double fromFixed824(std::int32_t raw)
{
    return std::ldexp(static_cast<double>(raw), -kFixedFractionBits);
}

// uses-cert: stamp GOLD EA13-E893-C2B2-AAC6
std::expected<std::int32_t, DspError> gainDbToFixed824(double db)
{
    if (!std::isfinite(db) || db > kMaxGainDb) {
        return std::unexpected(DspError::BadArgument);
    }
    return toFixed824(std::pow(kDbBase, db / kDbDivisor));
}

}  // namespace dsp
