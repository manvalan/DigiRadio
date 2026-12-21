// uses-cert: stamp-file GOLD 1ADC-5E46-F44D-6B07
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

/// Saved stations, listed and added to.
constexpr char kStationsPath[] = "/api/stations";

/// Deleting a saved station.
constexpr char kStationsRemovePath[] = "/api/stations/remove";

/// Moving a saved station.
constexpr char kStationsReorderPath[] = "/api/stations/reorder";

/// Resetting a list of saved stations that cannot be read.
constexpr char kStationsResetPath[] = "/api/stations/reset";

/// Recalling a saved station.
constexpr char kStationsTunePath[] = "/api/stations/tune";

/// Diagnostics report.
constexpr char kDiagPath[] = "/api/diag";

/// Rows of the route table.
constexpr std::size_t kApiRouteCount = 14;

}  // namespace api
