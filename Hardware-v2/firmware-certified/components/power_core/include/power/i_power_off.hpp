// uses-cert: stamp-file GOLD 235F-F971-B82D-D1B0
/// @file
/// Port to the sleep of the ESP32 that ends a shutdown.
#pragma once

#include "core/quantity.hpp"

namespace power {

/// Puts the ESP32 to sleep with the timer as its only wake: the board
/// starts again from the beginning when it wakes.
// uses-cert: stamp GOLD B436-634B-E20B-F43B
class IPowerOff {
public:
    /// Lets the concrete port release its resources.
    virtual ~IPowerOff() = default;

    /// Sleeps for the span. On the board it does not return; a fake does.
    virtual void sleepFor(core::Delay<core::s> span) = 0;
};

}  // namespace power
