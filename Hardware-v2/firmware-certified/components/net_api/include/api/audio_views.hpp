// uses-cert: stamp-file GOLD 2878-072A-9C61-2A9F
/// @file
/// The audio profile as the HTTP layer sees it. The owners of the domain map
/// their state into these values when the application is composed.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "api/api_constants.hpp"

namespace api {

/// What feeds the equalizer. Esp32 is web radio and phone audio; the app has
/// no token for it, so the profile writes it as "radio" and never reads it.
enum class AudioSource : std::uint8_t { Radio, Bluetooth, Beep, Esp32 };

/// Master volume in dB.
// uses-cert: stamp GOLD 3B97-3629-9465-AB6A
struct MasterView {
    /// Left channel.
    double leftDb = 0;
    /// Right channel.
    double rightDb = 0;
};

/// One band of the equalizer.
// uses-cert: stamp GOLD 8247-A688-E834-7D2D
struct EqBandView {
    /// Gain in dB.
    double gainDb = 0;
    /// Centre frequency in Hz.
    std::uint32_t centerHz = 0;
    /// Quality factor.
    double q = 0;
    /// The device ignores this band. Sent to the app, never read from it.
    bool locked = false;
};

/// Levels of the enhancements, 0 to 100.
// uses-cert: stamp GOLD 3F87-D55A-074F-4A3D
struct EnhancementsView {
    /// Stereo depth.
    std::uint8_t stereoLevel = 0;
    /// Bass boost.
    std::uint8_t bassLevel = 0;
};

/// The whole audio profile.
// uses-cert: stamp GOLD 3F64-00DF-45CB-0E73
struct AudioProfileView {
    /// Active source.
    AudioSource source = AudioSource::Radio;
    /// Master volume.
    MasterView master;
    /// Bands of the equalizer, in order.
    std::array<EqBandView, kEqBandCount> eq{};
    /// Enhancements.
    EnhancementsView enhancements;
};

}  // namespace api
