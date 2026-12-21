// uses-cert: stamp-file GOLD 1287-9766-A39D-7277
/// @file
/// Paths of the application API and the size of its route table.
#pragma once

#include <cstddef>

namespace api {

/// State of the tuner.
constexpr char kTunerStatusPath[] = "/api/tuner/status";

/// DAB programmes of the ensemble.
constexpr char kTunerServicesPath[] = "/api/tuner/services";

/// Tuning command.
constexpr char kTunerTunePath[] = "/api/tuner/tune";

/// Playing command.
constexpr char kTunerPlayPath[] = "/api/tuner/play";

/// Seeking command.
constexpr char kTunerSeekPath[] = "/api/tuner/seek";

/// Audio profile, read and written.
constexpr char kAudioProfilePath[] = "/api/audio/profile";

/// Rows of the route table.
constexpr std::size_t kApiRouteCount = 7;

}  // namespace api
