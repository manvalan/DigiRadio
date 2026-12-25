// uses-cert: stamp-file GOLD AA50-67EF-EC62-5DC6
/// @file
/// Limits of the list of saved networks and of its use.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace boot {

/// Most networks the board keeps: one of each namespace.
constexpr std::size_t kSavedNetworksMax = 2;

/// Longest a scan for one saved network may take; a scan of every channel
/// for one name takes about two and a half seconds.
constexpr core::Delay<core::ms> kSavedScanTimeLimit{3000};

}  // namespace boot
