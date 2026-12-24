// uses-cert: stamp-file GOLD 9249-43B3-AC96-7BEB
/// @file
/// Rounding of a wait in milliseconds to scheduler ticks. No ESP-IDF
/// header is needed, so it is tested on the host.
#pragma once

#include <cstdint>

namespace storage_shell {

/// Ticks to sleep for a wait of ms at tickRateHz ticks per second: rounded
/// up, and at least one so that other tasks run. A count that does not fit
/// is held at the largest 32-bit value rather than wrapped to a short wait.
[[nodiscard]] std::uint32_t delayTicks(std::uint32_t ms,
                                       std::uint32_t tickRateHz) noexcept;

}  // namespace storage_shell
