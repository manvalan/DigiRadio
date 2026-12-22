// uses-cert: stamp-file GOLD 3F2D-2B4E-AFBF-3549
/// @file
/// The token of each audio source, for writing and for reading.
#pragma once

#include <array>
#include <string_view>

#include "api/audio_views.hpp"
#include "api/json_keys.hpp"

namespace api {

/// One source and its token.
// uses-cert: stamp GOLD 14BD-C75B-C3BF-1706
struct AudioSourceToken {
    /// The source.
    AudioSource source;
    /// Value of "active_source".
    std::string_view token;
};

/// Every source the app has a token for.
inline constexpr std::array<AudioSourceToken, 3> kAudioSources{{
    {AudioSource::Radio, tokens::kSourceRadio},
    {AudioSource::Bluetooth, tokens::kSourceBluetooth},
    {AudioSource::Beep, tokens::kSourceBeep},
}};

}  // namespace api
