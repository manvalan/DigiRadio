// uses-cert: stamp-file GOLD 81A6-6DEC-A8AD-E2FE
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

/// Every source.
inline constexpr std::array<AudioSourceToken, 3> kAudioSources{{
    {AudioSource::Radio, tokens::kSourceRadio},
    {AudioSource::Bluetooth, tokens::kSourceBluetooth},
    {AudioSource::Beep, tokens::kSourceBeep},
}};

}  // namespace api
