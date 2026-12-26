// uses-cert: stamp-file GOLD 8603-CDE5-02DB-3DC2
/// @file
/// Values of the tests of the mixer adapter.
#pragma once

#include "core/quantity.hpp"

namespace dsp_ports::test {

/// The volume the listener chose, in tenths of a dB.
constexpr core::Level<core::ddB> kChosenVolume{-280};
/// The volume the chip holds, in dB and in tenths.
constexpr double kChipVolumeDb = -30.0;
constexpr core::Level<core::ddB> kChipVolume{-300};
/// A chip holding silence.
constexpr double kSilentVolumeDb = -90.0;
/// The trim the chip holds for Bluetooth.
constexpr double kChipTrimDb = -6.0;
constexpr core::Level<core::ddB> kChipTrim{-60};
/// Wanted levels.
constexpr core::Level<core::ddB> kWantedTrim{-30};
constexpr double kWantedTrimDb = -3.0;
constexpr core::Level<core::ddB> kWantedVolume{-250};
constexpr double kWantedVolumeDb = -25.0;
constexpr core::Level<core::ddB> kZeroLevel{0};
/// One step above the highest trim of an input, +12 dB.
constexpr core::Level<core::ddB> kTrimAboveTop{121};
/// A trim below the one the chip holds for the radio.
constexpr core::Level<core::ddB> kLoweredTrim{-50};
constexpr double kLoweredTrimDb = -5.0;

}  // namespace dsp_ports::test
