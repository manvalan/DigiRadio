// uses-cert: stamp-file GOLD 283D-24A3-AAB6-F958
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

/// Powers the analog domain on.
constexpr char kAnalogOnPath[] = "/api/analog/on";

/// Powers the analog domain off.
constexpr char kAnalogOffPath[] = "/api/analog/off";

/// Stores that the analog domain powers on by itself after boot.
constexpr char kAnalogAutoOnPath[] = "/api/analog/auto/on";

/// Stores that only a command powers the analog domain on.
constexpr char kAnalogAutoOffPath[] = "/api/analog/auto/off";

/// Rows of the route table.
constexpr std::size_t kApiRouteCount = 11;

}  // namespace api
