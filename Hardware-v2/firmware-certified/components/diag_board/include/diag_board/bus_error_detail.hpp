// uses-cert: stamp-file GOLD C613-69AF-0D76-200C
/// @file
/// The words of a failed exchange with a chip.
#pragma once

#include "platform/platform_error.hpp"

namespace diag {

/// nack, timeout, or bus_error for every other error.
[[nodiscard]] const char* busErrorDetail(
    platform::PlatformError error) noexcept;

}  // namespace diag
