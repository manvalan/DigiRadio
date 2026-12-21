// uses-cert: stamp-file GOLD 7199-712B-A4AE-FE13
/// @file
/// Values of the pairing window of the BT1058.
#pragma once

#include <cstdint>

namespace bt1058 {

/// Time the module stays visible for pairing after the command, in ms.
constexpr std::uint32_t kBtPairWindowMs = 120000;

}  // namespace bt1058
