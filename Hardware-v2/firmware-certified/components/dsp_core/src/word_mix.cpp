// uses-cert: stamp-file GOLD 5687-51AF-557F-E5C7
/// @file
/// Parameter words between two settings of a cell.

#include "dsp/word_mix.hpp"

#include <cstdint>

#include "dsp/sound_constants.hpp"

namespace dsp {

namespace {

/// Quotient rounded to the nearest, halves away from zero.
// uses-cert: stamp GOLD 8EC8-90BE-8B52-3E02
std::int64_t roundedDivision(std::int64_t value, std::int64_t divisor)
{
    const std::int64_t half = divisor / 2;
    const bool negative = (value < 0) != (divisor < 0);
    return (negative ? value - half : value + half) / divisor;
}

}  // namespace

// uses-cert: stamp GOLD 9D0F-96A9-36B5-156C
ParamWord scaledWord(ParamWord rest, ParamWord full, int percent) noexcept
{
    const std::int64_t span =
        std::int64_t{full.value()} - std::int64_t{rest.value()};
    return ParamWord{static_cast<std::int32_t>(
        rest.value() + roundedDivision(span * percent, kEnhanceFull))};
}

// uses-cert: stamp GOLD 4691-82DC-F4EB-C8B8
ParamWord mixedWord(ParamWord rest, ParamWord full,
                    EnhanceLevel level) noexcept
{
    return scaledWord(rest, full, level.percent());
}

// uses-cert: stamp GOLD BD14-052B-887F-5C2F
std::expected<EnhanceLevel, DspError> levelOfWord(
    ParamWord rest, ParamWord full, ParamWord held)
{
    const std::int64_t span =
        std::int64_t{full.value()} - std::int64_t{rest.value()};
    const std::int64_t part =
        std::int64_t{held.value()} - std::int64_t{rest.value()};
    const auto percent = static_cast<int>(
        roundedDivision(part * kEnhanceFull, span));
    return EnhanceLevel::make(percent).transform_error(
        [](DspError) { return DspError::Unhealthy; });
}

}  // namespace dsp
