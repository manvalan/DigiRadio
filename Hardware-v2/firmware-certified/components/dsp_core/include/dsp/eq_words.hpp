// uses-cert: stamp-file GOLD 15C2-BF65-C58E-A71D
/// @file
/// The 8.24 words of a biquad as the cells of an EQ stage hold them.
#pragma once

#include <expected>

#include "dsp/biquad.hpp"
#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// The words of one stage, how many they are and their places: the same in
/// both banks.
using v6::EqWords;
using v6::kEqCoefficientCount;
using v6::kEqSlotA1;
using v6::kEqSlotA2;
using v6::kEqSlotB0;
using v6::kEqSlotB1;
using v6::kEqSlotB2;

/// Converts the coefficients to 8.24 and puts them in memory order. A NaN,
/// infinite or saturating coefficient is DspError::BadArgument: a filter is
/// never altered silently. A filter that is not stable once rounded is
/// DspError::Unstable.
[[nodiscard]] std::expected<EqWords, DspError> eqWords(const Biquad& filter);

}  // namespace dsp
