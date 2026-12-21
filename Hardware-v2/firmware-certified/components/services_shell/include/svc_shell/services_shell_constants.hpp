// uses-cert: stamp-file GOLD 67B9-5DD8-CBB9-0532
/// @file
/// Sizes of the shell of the services.
#pragma once

#include <cstddef>
#include <cstdint>

namespace svc_shell {

/// Longest value the services store: room for the twenty stations.
inline constexpr std::size_t kServicesBlobMaxBytes = 1024;

/// Time between two attempts to load a station list not loaded yet.
inline constexpr std::uint32_t kStationsReloadPeriodMs = 5000;

}  // namespace svc_shell
