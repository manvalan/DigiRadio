// uses-cert: stamp-file GOLD 7EB1-5224-31CA-B618
/// @file
/// Sizes used by the radio service.
#pragma once

#include <cstddef>

namespace radio {

/// Scratch buffer of the check of the image store, on the stack of the task
/// that builds the service.
constexpr std::size_t kStoreScratchBytes = 512;

}  // namespace radio
