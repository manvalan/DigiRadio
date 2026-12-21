// uses-cert: stamp-file GOLD 5FFD-D29F-56B7-E088
/// @file
/// Seam over the ESP-IDF restart call, with the delay the caller asks for.
#pragma once

#include <cstdint>

namespace boot_shell {

/// Reboots the board after a delay.
// uses-cert: stamp GOLD F8D5-A1A6-172C-6875
class IEspRestartApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRestartApi() = default;

    /// Reboots the board once delayMs milliseconds have passed. Whether the
    /// call returns before that is up to the implementation.
    virtual void restartAfter(std::uint32_t delayMs) = 0;
};

}  // namespace boot_shell
