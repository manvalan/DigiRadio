// uses-cert: stamp-file GOLD 4423-52EA-9155-9E2A
/// @file
/// Parameter words between two settings of a cell. Pure functions.
#pragma once

#include "dsp/enhance_level.hpp"
#include "dsp/param_word.hpp"

namespace dsp {

/// The word `percent` hundredths of the way from `rest` to `full`, rounded
/// to the nearest; `percent` may exceed 100 to go past `full`.
[[nodiscard]] ParamWord scaledWord(ParamWord rest, ParamWord full,
                                   int percent) noexcept;

/// The word of an enhancement at this level: `rest` at 0, `full` at 100.
[[nodiscard]] ParamWord mixedWord(ParamWord rest, ParamWord full,
                                  EnhanceLevel level) noexcept;

/// The level at which mixedWord gives `held`; a word outside the range of
/// the two ends is DspError::Unhealthy.
[[nodiscard]] std::expected<EnhanceLevel, DspError> levelOfWord(
    ParamWord rest, ParamWord full, ParamWord held);

}  // namespace dsp
