// uses-cert: stamp-file GOLD 94E1-D3C9-8CEE-16F3
/// @file
/// Sizes of the equalizer presets. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp {

/// Longest name of a preset, in bytes.
constexpr std::size_t kPresetNameMaxBytes = 24;

/// Slots of the presets the user saves.
// uses-cert: stamp GOLD AEFD-3DAB-AFE3-777D
struct UserPresetSlotRange {
    /// First slot.
    static constexpr std::uint8_t kMin = 0;
    /// Last slot.
    static constexpr std::uint8_t kMax = 9;
};

/// How many presets the user can keep.
constexpr std::size_t kUserPresetCount =
    UserPresetSlotRange::kMax - UserPresetSlotRange::kMin + 1;

}  // namespace dsp
