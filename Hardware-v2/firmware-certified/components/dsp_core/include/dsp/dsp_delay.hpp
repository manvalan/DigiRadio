// uses-cert: stamp-file GOLD 86CB-F89A-8758-FF0B
/// @file
/// Port that waits for real time to pass.
#pragma once

#include <cstdint>

namespace dsp {

/// Waits between the steps of the chip start.
// uses-cert: stamp GOLD 0B43-5EBB-F0EC-5F88
class IDspDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDspDelay() = default;

    /// Blocks for at least the given number of milliseconds.
    virtual void waitMs(std::uint32_t milliseconds) = 0;
};

}  // namespace dsp
