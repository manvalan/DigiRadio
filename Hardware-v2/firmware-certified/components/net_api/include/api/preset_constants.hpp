// uses-cert: stamp-file GOLD 15B7-216D-EB5D-538E
/// @file
/// Limits of the sound presets. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api {

/// Factory presets, whose ids start at 0.
constexpr std::int64_t kFactoryPresets = 6;

/// Id of the preset of the first user slot.
constexpr std::int64_t kFirstUserPresetId = 10;

/// Places for the presets of the listener.
constexpr std::size_t kUserPresetSlots = 10;

/// Longest preset name, in bytes of UTF-8.
constexpr std::size_t kMaxPresetNameBytes = 15;

/// The delete character, which no name may hold.
constexpr char kDeleteCharacter = '\x7f';

/// Numbers of the user slots.
// uses-cert: stamp GOLD 2B0B-25B7-20EF-F214
struct UserSlotRange {
    /// First slot.
    static constexpr std::uint8_t kMin = 0;
    /// Last slot.
    static constexpr std::uint8_t kMax = 9;
};

/// Gain of one equalizer band of a preset, in dB.
// uses-cert: stamp GOLD 37BA-43BA-80AD-738E
struct PresetGainRange {
    /// Largest cut.
    static constexpr double kMin = -12;
    /// Largest boost.
    static constexpr double kMax = 12;
    /// A band left flat.
    static constexpr double kStart = 0;
};

}  // namespace api
