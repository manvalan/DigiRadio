// uses-cert: stamp-file GOLD C036-B83A-618D-EBDA
/// @file
/// The members of "fm_audio" in /api/tuner/signal.
#pragma once

#include <string_view>

namespace api::keys {

/// The FM audio; null in DAB and when the tuner could not read it.
constexpr std::string_view kFmAudio = "fm_audio";

/// Stereo separation, in percent.
constexpr std::string_view kSeparationPct = "separation_pct";

/// Audio cut-off of the high cut, in kHz with one decimal.
constexpr std::string_view kHighcutKhz = "highcut_khz";

/// Attenuation of the soft mute, in dB.
constexpr std::string_view kSoftmuteDb = "softmute_db";

/// Whether soft mute, high cut and blend have reached their targets.
constexpr std::string_view kSettled = "settled";

}  // namespace api::keys
