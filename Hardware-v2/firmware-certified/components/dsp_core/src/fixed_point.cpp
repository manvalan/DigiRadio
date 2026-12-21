// uses-cert: stamp-file GOLD C77D-52C7-F8D5-0589
/// @file
/// Signed 8.24 fixed point of the ADAU1452 parameter cells.

#include "dsp/fixed_point.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace dsp {

// uses-cert: stamp GOLD 38D4-9166-3E8D-1DD6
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

// uses-cert: stamp GOLD 96DE-F284-043D-8B31
double fromFixed824(std::int32_t raw)
{
    return std::ldexp(static_cast<double>(raw), -kFixedFractionBits);
}

// uses-cert: stamp GOLD FDC8-B1A7-C76D-6EB8
std::expected<std::int32_t, DspError> gainDbToFixed824(double db)
{
    if (!std::isfinite(db) || db > kMaxGainDb) {
        return std::unexpected(DspError::BadArgument);
    }
    return toFixed824(std::pow(kDbBase, db / kDbDivisor));
}

}  // namespace dsp
