// uses-cert: stamp-file GOLD 8032-9D09-DCC6-11BF
/// @file
/// Seam over the ESP-IDF calls that start the network stack.
#pragma once

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The two calls that bring up the TCP/IP stack of the chip.
// uses-cert: stamp GOLD 8A45-89C8-14B9-34EC
class IEspNetifApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspNetifApi() = default;

    /// Initialises the TCP/IP stack.
    [[nodiscard]] virtual EspResult<void> initNetif() = 0;

    /// Creates the default system event loop.
    [[nodiscard]] virtual EspResult<void> createEventLoop() = 0;
};

}  // namespace boot_shell
