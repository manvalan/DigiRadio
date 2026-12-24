// uses-cert: stamp-file GOLD CBD0-F290-29F2-5A77
/// @file
/// Values used by the tests of the stored volume.
#pragma once

#include <cstdint>
#include <vector>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

namespace svc_test {

/// A volume with a tenth, below zero.
constexpr auto kTenthsVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-125});

/// Its two stored bytes, low byte first.
constexpr std::uint8_t kTenthsLowByte = 0x83;
constexpr std::uint8_t kTenthsHighByte = 0xFF;

/// The loudest volume and its two stored bytes.
constexpr auto kLoudestVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{120});
constexpr std::uint8_t kLoudestLowByte = 0x78;

/// 121 tenths, one step above the range.
constexpr std::uint8_t kAboveRangeLowByte = 0x79;

/// -40 dB as one signed byte of the old formats.
constexpr std::uint8_t kOldVolumeByte = 0xD8;

/// -400 tenths, the two bytes of the same volume.
constexpr std::uint8_t kWidenedLowByte = 0x70;
constexpr std::uint8_t kWidenedHighByte = 0xFE;

/// Bytes around the volume, to see that they are kept.
constexpr std::uint8_t kBefore = 0x11;
constexpr std::uint8_t kAfter = 0x22;

}  // namespace svc_test
