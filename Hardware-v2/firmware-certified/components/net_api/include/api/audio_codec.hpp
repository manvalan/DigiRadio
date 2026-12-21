// uses-cert: stamp-file GOLD 03BC-0CF9-A562-686E
/// @file
/// JSON of /api/audio/profile, as the legacy firmware writes and reads it.
#pragma once

#include <string>

#include "api/audio_views.hpp"

namespace api {

/// Body of GET /api/audio/profile.
[[nodiscard]] std::string serializeAudioProfile(
    const AudioProfileView &profile);

}  // namespace api
