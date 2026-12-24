// uses-cert: stamp-file GOLD 727A-1F18-3700-7892
/// @file
/// Why the board last switched itself off, kept across the shutdown.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"

namespace power {

/// Why the board switched itself off.
enum class ShutdownCause : std::uint8_t {
    /// It has not, or nothing was recorded.
    None,
    /// The battery stayed critical without input.
    BatteryCritical,
    /// The storage command.
    Storage,
};

/// The cause written before the ship mode and read at the next start.
// uses-cert: stamp GOLD 1674-9FF9-A9F6-8F17
class IShutdownRecord {
public:
    /// Lets the concrete record release its resources.
    virtual ~IShutdownRecord() = default;

    /// Stores the cause and makes it durable.
    [[nodiscard]] virtual platform::PlatformStatus record(
        ShutdownCause cause) = 0;

    /// The cause found at the start; None when there was none.
    [[nodiscard]] virtual ShutdownCause last() const = 0;
};

}  // namespace power
