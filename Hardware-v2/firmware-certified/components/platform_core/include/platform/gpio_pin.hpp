// uses-cert: stamp-file GOLD E9FB-6751-0194-7535
/// @file
/// Interface of one GPIO pin as the board drivers use it.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"

namespace platform {

/// One GPIO line. Output drives a level. Releasing the line puts it back in
/// input with no pull, so the line floats (high impedance).
// uses-cert: stamp GOLD 161D-5BD5-A333-AC01
class IGpioPin {
public:
    /// Lets the concrete pin release its resources.
    virtual ~IGpioPin() = default;

    /// Drives the line to the given level, 0 or 1.
    [[nodiscard]] virtual PlatformStatus setOutput(
        std::uint8_t level) = 0;

    /// Level on the line now.
    [[nodiscard]] virtual PlatformResult<std::uint8_t> readLevel() const = 0;

    /// Puts the line back in input with no pull, so it floats.
    [[nodiscard]] virtual PlatformStatus releaseToHighZ() = 0;

protected:
    /// Only concrete pins are built; copying a pin would share its line.
    IGpioPin() = default;
    IGpioPin(const IGpioPin&) = delete;
    IGpioPin& operator=(const IGpioPin&) = delete;
};

}  // namespace platform
