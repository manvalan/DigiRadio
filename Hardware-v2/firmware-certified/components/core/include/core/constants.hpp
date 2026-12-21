// uses-cert: stamp-file GOLD B0CF-C9F3-785F-2D30
/// @file
/// Named values of the core component.
#pragma once

#include <cstdint>

namespace core {

/// Name reported by the skeleton firmware.
constexpr char kSkeletonName[] = "digiradio-certified";

/// Character between the numbers of a version.
constexpr char kVersionSeparator = '.';

// Volume, in tenths of a decibel. Source: design of the common types,
// approved by the Architetto: the app and the previous firmware reach +12 dB.

/// Quietest volume.
constexpr std::int32_t kMinVolumeDeciDecibels = -800;

/// Loudest volume.
constexpr std::int32_t kMaxVolumeDeciDecibels = 120;

/// Loudest volume the radio may start at.
constexpr std::int32_t kMaxStartupVolumeDeciDecibels = -300;

}  // namespace core
