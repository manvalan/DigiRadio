// uses-cert: stamp-file GOLD 810B-2349-1A16-449B
/// @file
/// Length limits of the NVS names used by the boot path.
#pragma once

#include <cstddef>

namespace boot {

/// Longest NVS namespace or key name in characters (ESP-IDF limit).
constexpr std::size_t kNvsNameMaxLength = 15;

}  // namespace boot
