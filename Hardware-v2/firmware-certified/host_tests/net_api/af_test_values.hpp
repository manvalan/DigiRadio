// uses-cert: stamp-file GOLD C798-EA93-6E44-EFB9
/// @file
/// Values of the tests of the following endpoint.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace api_test {

/// Frequencies of the last change, in kHz.
constexpr core::Frequency<core::kHz> kAfFrom{98000};
constexpr core::Frequency<core::kHz> kAfTo{99500};

/// Counters.
constexpr std::uint32_t kAfHunts = 7;
constexpr std::uint32_t kAfSwitches = 3;

/// Minutes set by a request.
constexpr std::uint16_t kAfMinutes = 30;

}  // namespace api_test
