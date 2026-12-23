// uses-cert: stamp-file GOLD C476-EE12-A473-36B6
/// @file
/// Durations and stack figures of the timing tests. Values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace storage_test {

inline constexpr std::uint32_t kShortBlockMs = 100;
inline constexpr std::uint32_t kSlowBlockMs = 4110;
inline constexpr std::uint32_t kLastBlockMs = 200;
inline constexpr std::size_t kSlowBlockAt = 3;
inline constexpr std::uint32_t kEmptyFsMs = 300;
inline constexpr std::uint32_t kMountMs = 700;
inline constexpr std::uint32_t kLeftoversMs = 40;
inline constexpr std::uint32_t kNearWrapMs = 0xFFFFFFF0U;
inline constexpr core::Size<core::bytes> kFsStackFree{1500};
inline constexpr core::Size<core::bytes> kServicesStackFree{2600};

inline constexpr core::Delay<core::ms> kShownFormat{1050000};
inline constexpr core::Delay<core::ms> kShownBlock{4110};
inline constexpr core::Delay<core::ms> kShownTail{900};
inline constexpr core::Delay<core::ms> kShownMount{700};
inline constexpr core::Delay<core::ms> kShownSilence{4220};

}  // namespace storage_test
