// uses-cert: stamp-file GOLD 7883-B046-BF2B-1A16
/// @file
/// Port that waits for real time to pass.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace dsp {

/// Waits between the steps of the chip start.
// uses-cert: stamp GOLD 5EC5-112D-BCB6-0DFA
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
