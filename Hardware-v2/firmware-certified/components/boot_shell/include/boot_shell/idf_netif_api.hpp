// uses-cert: stamp-file GOLD 3A33-8AD5-013C-1F3B
/// @file
/// ESP-IDF implementation of the network stack seam. Compiled for the target
/// only.
#pragma once

#include "boot_shell/esp_netif_api.hpp"

namespace boot_shell {

/// Forwards to esp_netif and to the default event loop.
// uses-cert: stamp GOLD 3BF4-0599-823F-EAD6
class IdfNetifApi final : public IEspNetifApi {
public:
    /// Initialises the TCP/IP stack.
    [[nodiscard]] EspResult<void> initNetif() override;

    /// Creates the default system event loop.
    [[nodiscard]] EspResult<void> createEventLoop() override;
};

}  // namespace boot_shell
