// uses-cert: stamp-file GOLD F1A6-DBEF-9661-B1C1
/// @file
/// Interface of one GPIO pin as the board drivers use it.
#pragma once

#include "core/pin_level.hpp"
#include "platform/platform_error.hpp"

namespace platform {

/// One GPIO line. Output drives a level. Releasing the line puts it back in
/// input with no pull, so the line floats (high impedance).
// uses-cert: stamp GOLD 0DF0-0DDD-2CDC-5111
class IGpioPin {
public:
    /// Lets the concrete pin release its resources.
    virtual ~IGpioPin() = default;

    /// Drives the line to the given level.
    [[nodiscard]] virtual PlatformStatus setOutput(
        core::PinLevel level) = 0;

    /// Level on the line now.
    [[nodiscard]] virtual PlatformResult<core::PinLevel> readLevel()
        const = 0;

    /// Puts the line back in input with no pull, so it floats.
    [[nodiscard]] virtual PlatformStatus releaseToHighZ() = 0;

protected:
    /// Only concrete pins are built; copying a pin would share its line.
    IGpioPin() = default;
    IGpioPin(const IGpioPin&) = delete;
    IGpioPin& operator=(const IGpioPin&) = delete;
};

}  // namespace platform
