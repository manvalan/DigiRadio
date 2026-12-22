// uses-cert: stamp-file GOLD 0FAF-DED4-481F-B162
/// @file
/// Bodies of the DSP features routes.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/dsp_feature_types.hpp"

namespace api {

/// The change of a body. Unknown members are ignored; one wrong member
/// refuses the whole body.
[[nodiscard]] std::expected<DspFeatureChange, ApiError> parseDspFeatureChange(
    std::string_view body);

/// The settings and state, with the names and order of the legacy firmware.
[[nodiscard]] std::string serializeDspFeatures(const DspFeaturesView& view);

}  // namespace api
