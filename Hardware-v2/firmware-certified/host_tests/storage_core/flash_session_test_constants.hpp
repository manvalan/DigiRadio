// uses-cert: stamp-file GOLD E388-E057-16F0-B9FB
/// @file
/// Values of the tests of the write gate and the pad lock. This file holds
/// values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace storage_test {

/// The wait of a user that does not get the pads.
inline constexpr core::Delay<core::ms> kPadWait{10};
/// A page that the tests program.
inline constexpr std::int64_t kSessionPage = 4096;
/// The byte it holds.
inline constexpr std::uint8_t kSessionByte = 0x5A;

}  // namespace storage_test
