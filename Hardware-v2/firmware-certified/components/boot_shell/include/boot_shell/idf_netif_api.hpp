// uses-cert: stamp-file GOLD 7792-FB13-AA45-329E
/// @file
/// ESP-IDF implementation of the network stack seam. Compiled for the target
/// only.
#pragma once

#include "boot_shell/esp_netif_api.hpp"

namespace boot_shell {

/// Forwards to esp_netif and to the default event loop.
// uses-cert: stamp GOLD 0C18-3C69-494F-1EB3
class IdfNetifApi final : public IEspNetifApi {
public:
    /// Initialises the TCP/IP stack.
    [[nodiscard]] EspResult<void> initNetif() override;

    /// Creates the default system event loop.
    [[nodiscard]] EspResult<void> createEventLoop() override;
};

}  // namespace boot_shell
