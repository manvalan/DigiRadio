// uses-cert: stamp-file GOLD 6EC8-A9BA-E536-2A42
/// @file
/// What the boot asks when it failed: whether to try once more.
#pragma once

#include "radio/radio_error.hpp"

namespace radio {

/// Told of a failed boot of the chip. The boot tries once more when the
/// answer is true, with what its IPowerUpSource gives then.
// uses-cert: stamp GOLD 8958-B0FF-BACB-6556
class IPowerUpFallback {
public:
    /// Lets the concrete fallback release its resources.
    virtual ~IPowerUpFallback() = default;

    /// True when the values of the next boot changed and are worth a try.
    [[nodiscard]] virtual bool fallBack(RadioError error) noexcept = 0;
};

}  // namespace radio
