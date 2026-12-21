// uses-cert: stamp-file GOLD 2FAD-828C-D99A-CCB9
/// @file
/// Turns the raw results of ESP-IDF calls into the results of the board
/// interfaces. No ESP-IDF header is needed, so it is tested on the host.
#pragma once

#include <cstddef>

#include "platform/platform_error.hpp"

namespace platform_shell {

/// Error that stands for a failed ESP-IDF code. A code with no meaning of
/// its own, ESP_FAIL included, is a Driver error.
[[nodiscard]] platform::PlatformError toPlatformError(int espCode) noexcept;

/// Outcome of a command that returned the ESP-IDF code.
[[nodiscard]] platform::PlatformStatus statusOf(int espCode) noexcept;

/// Bytes sent, from the count a UART write returned: a negative count is a
/// Driver error.
[[nodiscard]] platform::PlatformResult<std::size_t> sentBytes(
    int count) noexcept;

/// Bytes received, from the count a UART read returned: no byte is a
/// Timeout and a negative count is a Driver error.
[[nodiscard]] platform::PlatformResult<std::size_t> receivedBytes(
    int count) noexcept;

}  // namespace platform_shell
