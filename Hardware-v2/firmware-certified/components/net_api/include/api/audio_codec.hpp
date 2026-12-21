// uses-cert: stamp-file GOLD 86A1-4AE0-3C40-83CF
/// @file
/// JSON of /api/audio/profile, as the legacy firmware writes and reads it.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/audio_views.hpp"

namespace api {

/// Body of GET /api/audio/profile.
[[nodiscard]] std::string serializeAudioProfile(
    const AudioProfileView &profile);

/// Body of PUT /api/audio/profile. "enhancements" may be absent; "locked"
/// is not read; bands after the sixth are ignored. An unknown source is
/// OutOfRange, fewer than six bands MissingField.
[[nodiscard]] std::expected<AudioProfileView, ApiError> parseAudioProfile(
    std::string_view body);

}  // namespace api
