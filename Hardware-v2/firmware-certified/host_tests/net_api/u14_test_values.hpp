// uses-cert: stamp-file GOLD C850-97BE-DCB9-F77D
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
