// uses-cert: stamp-file GOLD 738A-6ED0-2DA8-5EF4
/// @file
/// The ACF state of the FM audio tests and what the view must say.
#pragma once

#include <cstdint>

namespace radio_test {

/// Separation, cut-off and attenuation of the state read.
constexpr std::int32_t kAudioSeparationPct = 37;
constexpr std::int32_t kAudioHighCutHz = 4000;
constexpr std::int32_t kAudioSoftMuteDb = 8;

/// The full separation.
constexpr std::int32_t kAudioFullSeparationPct = 100;

/// SNR and RSSI of the FM measure under the state.
constexpr std::int8_t kAudioSnr = 30;
constexpr std::int8_t kAudioRssi = 50;

}  // namespace radio_test
