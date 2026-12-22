// uses-cert: stamp-file GOLD D824-0B20-A08E-217B
/// @file
/// Seam over the ESP-IDF calls of the access point.
#pragma once

#include "boot_shell/esp_values.hpp"
#include "setup_ap/ap_config.hpp"

namespace setup_ap_shell {

/// The access point side of the Wi-Fi driver. Only values of this project
/// cross it; the decisions live in the class that uses it.
// uses-cert: stamp GOLD EDD0-FB75-6A28-0B61
class IEspSoftApApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspSoftApApi() = default;

    /// Creates the network interface of the access point, once.
    [[nodiscard]] virtual boot_shell::EspResult<void> createInterface() = 0;

    /// Takes the radio off the air, so that the access point can be set up
    /// before anyone sees it.
    [[nodiscard]] virtual boot_shell::EspResult<void> stopRadio() = 0;

    /// Adds the access point to the station; settings are kept in RAM.
    [[nodiscard]] virtual boot_shell::EspResult<void>
    enterAccessPointAndStation() = 0;

    /// Sets name, passphrase and limits of the access point.
    [[nodiscard]] virtual boot_shell::EspResult<void> configure(
        const setup_ap::ApConfig& config) = 0;

    /// Puts the radio on the air in the mode it holds.
    [[nodiscard]] virtual boot_shell::EspResult<void> startRadio() = 0;

    /// Goes back to the station only.
    [[nodiscard]] virtual boot_shell::EspResult<void> leaveAccessPoint() = 0;
};

}  // namespace setup_ap_shell
