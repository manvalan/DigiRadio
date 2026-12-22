// uses-cert: stamp-file GOLD 47E2-DEE5-9390-E2D7
/// @file
/// Values of the line probe tests. Values only.
#pragma once

#include <chrono>
#include <cstdint>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

namespace dsp_ports::test {

/// -12.3 dB, as the chip would give it.
constexpr double kChipVolumeDb = -12.3;
constexpr core::Level<core::ddB> kChipVolume{-123};
/// Outside the volumes the radio can play at.
constexpr double kImplausibleDb = -200;
constexpr core::Delay<core::ms> kLongWait{5000};
constexpr core::Delay<core::ms> kBriefWait{1};
constexpr core::Level<core::ddBFS> kSeenLeft{-40};
constexpr core::Level<core::ddBFS> kSeenRight{-50};
constexpr std::uint8_t kReads = 10;

}  // namespace dsp_ports::test
