// uses-cert: stamp-file GOLD 74E2-811B-4917-812D
/// @file
/// Sizes of the shell of the services.
#pragma once

#include <cstddef>

namespace svc_shell {

/// Longest value the services store: room for the twenty stations.
inline constexpr std::size_t kServicesBlobMaxBytes = 1024;

}  // namespace svc_shell
