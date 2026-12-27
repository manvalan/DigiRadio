// uses-cert: stamp-file GOLD 2C20-7736-4E15-5A66
/// @file
/// Values of the tests of the streams.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace stream_test {

/// Lengths around the limits of a URL.
constexpr std::size_t kShortestUrl = 8;
constexpr std::size_t kTooShortUrl = 7;
constexpr std::size_t kLongestUrl = 200;
constexpr std::size_t kTooLongUrl = 201;

/// Lengths around the limit of a title.
constexpr std::size_t kTitleLimit = 128;
constexpr std::size_t kBelowTitleLimit = 127;
constexpr std::size_t kLongTitle = 300;

/// ICY intervals.
constexpr core::Size<core::bytes> kNoInterval{0};
constexpr core::Size<core::bytes> kUsualInterval{8192};
constexpr core::Size<core::bytes> kLargestInterval{65535};

/// Amounts of the ring.
constexpr core::Size<core::bytes> kEmptyRing{0};
constexpr core::Size<core::bytes> kHalfRing{131072};
constexpr core::Size<core::bytes> kFullRing{262144};
constexpr core::Size<core::bytes> kOversizeRing{262145};
constexpr core::Size<core::bytes> kNegativeBytes{-1};

/// Every sample rate of MPEG audio and AAC.
constexpr auto kValidRates = std::to_array<std::int32_t>(
    {8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000});
constexpr core::Frequency<core::Hz> kRateTooLow{7999};
constexpr core::Frequency<core::Hz> kRateBetween{44000};
constexpr core::Frequency<core::Hz> kRateTooHigh{96000};

/// Channels.
constexpr std::uint8_t kNoChannel = 0;
constexpr std::uint8_t kStereo = 2;
constexpr std::uint8_t kSurround = 6;

/// Bitrates.
constexpr std::uint16_t kBitrateTooLow = 7;
constexpr std::uint16_t kBitrateLowest = 8;
constexpr std::uint16_t kBitrateHighest = 512;
constexpr std::uint16_t kBitrateTooHigh = 513;

/// Corrections of the drift.
constexpr core::Deviation<core::ppm> kSmallDrift{-37};
constexpr core::Deviation<core::ppm> kDriftLimit{500};
constexpr core::Deviation<core::ppm> kDriftFloor{-500};
constexpr core::Deviation<core::ppm> kWildDrift{40000};
constexpr core::Deviation<core::ppm> kWildBackDrift{-40000};

/// A value no enum of the streams holds.
constexpr std::uint8_t kForeignValue = 200;

}  // namespace stream_test
