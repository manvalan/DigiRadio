// uses-cert: stamp-file GOLD 2059-2E63-690B-2DA9
/// @file
/// Values of the source selection.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace svc {

/// Time the output is left to settle after the mute and before the route
/// changes: the slew of the DSP program v5. To be confirmed by ear.
constexpr core::Delay<core::ms> kSourceMuteSettle{20};

/// What the BT1058 does: send the radio's sound to a speaker, or receive
/// sound to play.
enum class BluetoothRole : std::uint8_t { A2dpSource, Sink };

/// Its role in this product. While it sends, Bluetooth is not a source.
constexpr BluetoothRole kBluetoothRole = BluetoothRole::A2dpSource;

}  // namespace svc
