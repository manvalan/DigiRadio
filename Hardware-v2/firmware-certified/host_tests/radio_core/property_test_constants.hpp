// uses-cert: stamp-file GOLD D8FA-B825-631B-743D
/// @file
/// Values that the property tests expect, written by hand.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace radio_test {

/// Sample rate the bus runs at and one it does not.
constexpr core::Frequency<core::Hz> kGoodRate{48000};
constexpr core::Frequency<core::Hz> kOtherRate{44100};

/// Seek limits that are accepted, in kHz.
constexpr core::Frequency<core::kHz> kSeekLow{87500};
constexpr core::Frequency<core::kHz> kSeekHigh{108000};

/// Limits below the band, above it and off the 10 kHz grid.
constexpr std::array<core::Frequency<core::kHz>, 3> kBadSeek = {
    core::Frequency<core::kHz>{87400}, core::Frequency<core::kHz>{108100},
    core::Frequency<core::kHz>{87505}};

/// A spacing of the chip and one it does not have.
constexpr core::Frequency<core::kHz> kGoodSpacing{50};
constexpr core::Frequency<core::kHz> kBadSpacing{150};

/// DAB_EVENT_INTERRUPT_SOURCE after BOOT and while following.
constexpr std::uint8_t kEventSourceAfterBoot = 0x0001;
constexpr std::uint8_t kEventSourceFollowing = 0x000F;

}  // namespace radio_test
