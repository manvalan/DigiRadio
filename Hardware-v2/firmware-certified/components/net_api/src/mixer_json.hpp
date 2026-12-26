// uses-cert: stamp-file GOLD 8928-179A-09BE-CB98
/// @file
/// What the codecs of the mixer, of v5.1 and of v6, share.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <string>

#include "api/api_error.hpp"
#include "api/json_builder.hpp"
#include "api/level_meters.hpp"
#include "core/quantity.hpp"
#include "dsp/mixer_names.hpp"
#include "dsp/mixer_types.hpp"

namespace api {

/// A level of the mixer in dB, with its one decimal.
[[nodiscard]] FormattedNumber tenthsInDb(core::Level<core::ddB> level);

/// The level of a number of dB, to the tenth; a huge one is held at the
/// bound, beyond every strip.
[[nodiscard]] core::Level<core::ddB> levelFromDb(double db);

/// Adds the two channels of the meter of an input, or null.
void addMeter(JsonBuilder& strip, dsp::MixerInput input,
              const std::optional<DspVuView>& meters);

/// The number of the strip with that name among those not yet read.
template <typename Id>
// uses-cert: stamp GOLD A768-E5FE-C5B9-0441
std::expected<std::size_t, ApiError> takeStrip(
    const std::string& name, std::array<bool, dsp::kMixerStripCount>& read)
{
    for (std::size_t at = 0; at < dsp::kMixerStripCount; ++at) {
        if (dsp::nameOf(static_cast<Id>(at)) == name && !read[at]) {
            read[at] = true;
            return at;
        }
    }
    return std::unexpected(ApiError::OutOfRange);
}

}  // namespace api
