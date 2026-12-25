// uses-cert: stamp-file GOLD 997D-4990-F037-7BCF
/// @file
/// Limits of the list of saved networks and of its use.
#pragma once

#include <cstddef>

namespace boot {

/// Most networks the board keeps: one of each namespace.
constexpr std::size_t kSavedNetworksMax = 2;

}  // namespace boot
