// uses-cert: stamp-file GOLD 3F61-6C06-D44F-0E33
/// @file
/// Values the tests of the sleep kept of the Wi-Fi station expect.
#pragma once

#include <cstdint>

namespace power_save_test {

/// The most times the start gives the sleep kept, as §15 of
/// elementi/rete-lenta-scheda1.md fixes it.
constexpr std::uint32_t kExpectedReapplyLimit = 3;

}  // namespace power_save_test
