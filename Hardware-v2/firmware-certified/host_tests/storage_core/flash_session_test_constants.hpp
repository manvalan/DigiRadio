// uses-cert: stamp-file GOLD 51F1-7230-1EEB-D479
/// @file
/// Values of the tests of the write gate and the pad lock. This file holds
/// values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace storage_test {

/// The wait of a user that does not get the pads.
inline constexpr core::Delay<core::ms> kPadWait{10};
/// A wait long enough for any holder of the tests to finish.
inline constexpr core::Delay<core::ms> kPadLongWait{1000};
/// How long a holder keeps the pads before it frees them.
inline constexpr core::Delay<core::ms> kPadHold{20};
/// What a give-up may come after the end of its wait, on a busy host.
inline constexpr core::Delay<core::ms> kPadWaitSlack{200};
/// Users that compete for the pads, and the turns each one takes.
inline constexpr int kPadUsers = 4;
inline constexpr int kPadTurns = 200;
/// A page that the tests program.
inline constexpr std::int64_t kSessionPage = 4096;
/// The byte it holds.
inline constexpr std::uint8_t kSessionByte = 0x5A;

}  // namespace storage_test
