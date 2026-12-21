// uses-cert: stamp-file GOLD C956-1CD3-AD54-28F5
/// @file
/// Values of the source selection.
#pragma once

#include <cstdint>

namespace svc {

/// Time the output is left to settle after the mute and before the route
/// changes, in ms: the slew of the DSP program v5. To be confirmed by ear.
constexpr std::uint32_t kSourceMuteSettleMs = 20;

/// What the BT1058 does: send the radio's sound to a speaker, or receive
/// sound to play.
enum class BluetoothRole : std::uint8_t { A2dpSource, Sink };

/// Its role in this product. While it sends, Bluetooth is not a source.
constexpr BluetoothRole kBluetoothRole = BluetoothRole::A2dpSource;

}  // namespace svc
