// uses-cert: stamp-file GOLD BC5B-5F13-FED0-7FC5
/// @file
/// The 8.24 words of a biquad as the cells of an EQ stage hold them.
#pragma once

#include <expected>

#include "dsp/biquad.hpp"
#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Converts the coefficients to 8.24 and puts them in memory order. A NaN,
/// infinite or saturating coefficient is DspError::BadArgument: a filter is
/// never altered silently. A filter that is not stable once rounded is
/// DspError::Unstable.
[[nodiscard]] std::expected<EqWords, DspError> eqWords(const Biquad& filter);

}  // namespace dsp
