// uses-cert: stamp-file GOLD 41B7-A8DD-CAA9-7B7B
/// @file
/// Ranges and fixed levels of the v6 scenes. Values only: no function lives
/// here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "dsp/mixer_constants.hpp"

namespace dsp::mixer {

/// Level of a channel at which nothing passes.
constexpr core::Level<core::ddB> kClosedLevel{-800};

/// Level of a channel that passes as it comes.
constexpr core::Level<core::ddB> kUnityLevel{0};

/// Gain of one channel of a strip.
// uses-cert: stamp GOLD 8101-A7D9-0E5C-BBBB
struct ChannelGainRange {
    /// Closed.
    static constexpr core::Level<core::ddB> kMin = kClosedLevel;
    /// Highest boost.
    static constexpr core::Level<core::ddB> kMax{120};
};

/// Level kept free ahead of the sum of the inputs.
// uses-cert: stamp GOLD 6C71-1033-B5E5-54C6
struct HeadroomRange {
    /// Most room.
    static constexpr core::Level<core::ddB> kMin{-120};
    /// None.
    static constexpr core::Level<core::ddB> kMax{0};
};

/// Slots of the scenes the user saves.
// uses-cert: stamp GOLD 7BCA-DE44-4251-59D3
struct UserSceneSlotRange {
    /// First slot.
    static constexpr std::uint8_t kMin = 1;
    /// Last slot.
    static constexpr std::uint8_t kMax = 8;
};

/// How many inputs can be open at once.
// uses-cert: stamp GOLD 371D-3010-34F9-41BC
struct OpenInputRange {
    /// None.
    static constexpr std::uint8_t kMin = 0;
    /// All of them.
    static constexpr std::uint8_t kMax = kMixerStripCount;
};

}  // namespace dsp::mixer
