// uses-cert: stamp-file GOLD 686A-83B7-BE50-FB34
/// @file
/// Seam over the ESP-IDF restart call, with the delay the caller asks for.
#pragma once

#include <cstdint>

namespace boot_shell {

/// Reboots the board after a delay, so that a reply can leave first.
// uses-cert: stamp GOLD 547D-1A30-2877-8559
class IEspRestartApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRestartApi() = default;

    /// Waits delayMs milliseconds, then reboots the board.
    virtual void restartAfter(std::uint32_t delayMs) = 0;
};

}  // namespace boot_shell
