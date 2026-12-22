// uses-cert: stamp-file GOLD 2EAB-8E8E-0B14-B816
/// @file
/// Port that waits for real time to pass.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace dsp {

/// Waits between the steps of the chip start.
// uses-cert: stamp GOLD 4F82-8F49-43B2-0352
class IDspDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDspDelay() = default;

    /// Blocks for at least the given number of milliseconds.
    virtual void waitMs(std::uint32_t milliseconds) = 0;

    /// Blocks for at least the given time; for waits below a millisecond.
    virtual void wait(core::Delay<core::us> time) = 0;
};

}  // namespace dsp
