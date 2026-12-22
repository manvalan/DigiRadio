// uses-cert: stamp-file GOLD 7985-F711-F0BB-88F0
/// @file
/// Sizes of the shell of the services.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace svc_shell {

/// Longest value the services store: room for the twenty stations.
inline constexpr std::size_t kServicesBlobMaxBytes = 1024;

/// Time between two attempts to load a station list not loaded yet.
inline constexpr core::Delay<core::ms> kStationsReloadPeriod{5000};

}  // namespace svc_shell
