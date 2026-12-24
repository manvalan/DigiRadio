// uses-cert: stamp-file GOLD 0DEB-053B-53AB-189F
/// @file
/// Values of the channel of the AT commands of the BT1058.
#pragma once

#include <cstdint>

namespace bt1058 {

/// Time the module has to answer a command with OK or ERROR, in ms.
constexpr std::uint32_t kBtCommandTimeoutMs = 2000;

}  // namespace bt1058
