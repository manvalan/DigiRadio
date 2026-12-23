// uses-cert: stamp-file GOLD 6C8D-BB7D-5923-5A38
/// @file
/// How often the original image is looked for. Values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace composition {

/// Runs of the job in one boot: the first and two retries of failed reads.
constexpr std::uint8_t kOriginalReadAttempts = 3;

/// Wait between two runs.
constexpr core::Delay<core::ms> kOriginalRetryWait{10000};

}  // namespace composition
