// uses-cert: stamp-file GOLD 3BFB-5EEE-3BA8-9D34
/// @file
/// Numbers of the RDS element. Nothing else in it holds a number.
#pragma once

#include <cstddef>

namespace radio {

/// Characters of a programme service name (IEC 62106).
inline constexpr std::size_t kPsCharacters = 8;

/// Most characters of a RadioText (IEC 62106).
inline constexpr std::size_t kRtCharacters = 64;

}  // namespace radio
