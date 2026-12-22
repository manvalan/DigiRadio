// uses-cert: stamp-file GOLD 6F0E-8D68-6B92-DEA3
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

/// Powers the analog domain on.
constexpr char kAnalogOnPath[] = "/api/analog/on";

/// Powers the analog domain off.
constexpr char kAnalogOffPath[] = "/api/analog/off";

/// Stores that the analog domain powers on by itself after boot.
constexpr char kAnalogAutoOnPath[] = "/api/analog/auto/on";

/// Stores that only a command powers the analog domain on.
constexpr char kAnalogAutoOffPath[] = "/api/analog/auto/off";

/// Self boot EEPROM of the DSP: what is known of it.
constexpr char kDspEepromPath[] = "/api/dsp/eeprom";

/// Reading and comparing the EEPROM of the DSP.
constexpr char kDspEepromReadPath[] = "/api/dsp/eeprom/read";

/// Service following, read and set.
constexpr char kTunerFollowPath[] = "/api/tuner/af";

/// Rows of the route table.
constexpr std::size_t kApiRouteCount = 22;

}  // namespace api
