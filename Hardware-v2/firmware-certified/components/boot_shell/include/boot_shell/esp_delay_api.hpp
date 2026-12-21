// uses-cert: stamp-file GOLD BF9F-1324-2FB2-F892
/// @file
/// Seam over the ESP-IDF call that blocks the calling task for a while.
#pragma once

#include <cstdint>

namespace boot_shell {

/// Blocks the calling task. The boot path waits only through this seam.
// uses-cert: stamp GOLD 1244-998D-2B67-0EE6
class IEspDelayApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspDelayApi() = default;

    /// Blocks the calling task for the given number of milliseconds.
    virtual void delayMs(std::uint32_t milliseconds) = 0;
};

}  // namespace boot_shell
