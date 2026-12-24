// uses-cert: stamp-file GOLD 1201-C607-D7DC-6262
/// @file
/// Expected values of the EEPROM endpoint tests.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api_test {

/// A report as a finished read gives it.
constexpr std::byte kSignatureRead{41};
constexpr std::uint32_t kCrcRead = 4000000000U;
constexpr std::int32_t kPercentRead = 100;
constexpr std::int64_t kCheckedAtMs = 5000;

}  // namespace api_test
