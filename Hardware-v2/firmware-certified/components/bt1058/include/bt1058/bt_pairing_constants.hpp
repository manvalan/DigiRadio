// uses-cert: stamp-file GOLD F809-6AF5-D4AF-CFF9
/// @file
/// Values of the pairing window of the BT1058.
#pragma once

#include <cstdint>

namespace bt1058 {

/// Time the module stays visible for pairing after the command, in ms.
constexpr std::uint32_t kBtPairWindowMs = 120000;

/// Pairing lines that fail one after the other before the window gives up:
/// PairOn is then taken back, PairOff asks for the reset of the module.
constexpr std::uint32_t kBtPairAttempts = 3;

}  // namespace bt1058
