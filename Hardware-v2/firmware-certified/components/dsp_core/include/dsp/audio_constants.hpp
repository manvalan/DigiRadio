// uses-cert: stamp-file GOLD 4B1E-EBCE-759B-DC25
/// @file
/// Levels, waits and cell pairs of the audio controls. Values only: no
/// function lives here.
#pragma once

#include <cstdint>

#include "dsp/cell_map_dynamics_constants.hpp"
#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/cell_override.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Steps per dB to which a volume read back is rounded, so that the 8.24
/// word of a level gives that level again.
constexpr double kReadStepsPerDb = 100.0;

/// Volume the export gives the program. The download replaces it with silence
/// (kStartSilent); VolumeRamp::volumeDb() reports it before the first ramp.
constexpr double kStartVolumeDb = -6.0;

/// Lowest audible volume; anything below it is silence.
constexpr double kMinVolumeDb = -80.0;

/// Highest volume accepted: the top of the range of the app, and the highest
/// gain a cell takes.
constexpr double kMaxVolumeDb = kMaxGainDb;

/// Level that stands for silence, just under the audible range.
constexpr double kSilenceVolumeDb = kMinVolumeDb - 1;

/// Largest change of one step of the volume ramp.
constexpr double kVolumeStepDb = 3.0;

/// Wait between two steps of the volume ramp.
constexpr std::uint32_t kVolumeStepWaitMs = 20;

/// Wait after a safeload trigger: more than one audio frame.
constexpr std::uint32_t kSafeloadSettleMs = 1;

/// Wait for the hardware slew of the source mute before switching.
constexpr std::uint32_t kSourceMuteSlewMs = 20;

/// Word of a mute cell that silences the signal.
constexpr std::int32_t kMuteClosed = 0;

/// Word of a mute cell that passes the signal: 1.0 in 8.24.
constexpr std::int32_t kMuteOpen = std::int32_t{1} << kFixedFractionBits;

/// Words of the beep gate cell: 1.0 in 8.24 sounds the beep, 0 stops it.
constexpr std::int32_t kBeepOn = std::int32_t{1} << kFixedFractionBits;
constexpr std::int32_t kBeepOff = 0;

/// Master volume cells.
constexpr StereoCells kMasterVolCells{kCellMasterVolLeft, kCellMasterVolRight};

/// Source mute cells.
constexpr StereoCells kSourceMuteCells{
    kCellSourceMuteLeft, kCellSourceMuteRight};

/// Loudness level written when the loudness is off: the word the program
/// ships. Lower words lift the bass up to 36 dB below 10 Hz, and on board 3
/// the master word kept both outputs at full scale (Michele, 23/12: off).
constexpr std::int32_t kLoudnessFlat = kShippedLoudnessSteer.value();
static_assert(static_cast<std::uint16_t>(kCellLoudnessSteer) ==
                  kCellLoudnessLevel,
              "the loudness cell of the two maps must be the same");

/// Bluetooth output mute cells.
constexpr StereoCells kOutputMuteCells{
    kCellOutputMuteLeft, kCellOutputMuteRight};

/// The program starts with the master volume silent: whoever owns the
/// volume raises it, and nothing plays at the level of the export before.
constexpr CellOverride kStartSilent{kMasterVolCells, ParamWord{kMuteClosed}};

}  // namespace dsp
