// uses-cert: stamp-file GOLD F835-078C-1792-A462
/// @file
/// The words of a failed exchange with a chip.
#pragma once

#include "platform/platform_error.hpp"

namespace diag {

/// nack, timeout, wrong_device, or bus_error for every other error.
[[nodiscard]] const char* busErrorDetail(
    platform::PlatformError error) noexcept;

}  // namespace diag
