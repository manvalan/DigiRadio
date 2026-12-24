// uses-cert: stamp-file GOLD 6564-9818-A3CA-83A9
/// @file
/// Parameter words between two settings of a cell.

#include "dsp/word_mix.hpp"

#include <cstdint>

#include "dsp/sound_constants.hpp"

namespace dsp {

namespace {

/// Quotient rounded to the nearest, halves away from zero.
// uses-cert: stamp GOLD 508F-6C7D-4011-6B06
std::int64_t roundedDivision(std::int64_t value, std::int64_t divisor)
{
    const std::int64_t half = divisor / 2;
    const bool negative = (value < 0) != (divisor < 0);
    return (negative ? value - half : value + half) / divisor;
}

}  // namespace

// uses-cert: stamp GOLD ED89-75A5-CF04-130E
ParamWord scaledWord(ParamWord rest, ParamWord full, int percent) noexcept
{
    const std::int64_t span =
        std::int64_t{full.value()} - std::int64_t{rest.value()};
    return ParamWord{static_cast<std::int32_t>(
        rest.value() + roundedDivision(span * percent, kEnhanceFull))};
}

// uses-cert: stamp GOLD A87C-6B00-CC4B-C122
ParamWord mixedWord(ParamWord rest, ParamWord full,
                    EnhanceLevel level) noexcept
{
    return scaledWord(rest, full, level.percent());
}

// uses-cert: stamp GOLD DCC1-413E-B884-8D0B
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
