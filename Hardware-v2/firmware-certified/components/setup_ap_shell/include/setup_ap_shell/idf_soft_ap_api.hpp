// uses-cert: stamp-file GOLD 9FA5-30E9-5F23-0AF2
/// @file
/// ESP-IDF implementation of the access point seam. Compiled for the target
/// only.
#pragma once

#include "setup_ap_shell/esp_soft_ap_api.hpp"

namespace setup_ap_shell {

/// Drives the ESP-IDF access point. The driver is initialised by the station,
/// which must have been started before any of these calls but the first.
// uses-cert: stamp GOLD F515-552E-1469-8EF6
class IdfSoftApApi final : public IEspSoftApApi {
public:
    /// Creates the access point interface with its default address, once.
    [[nodiscard]] boot_shell::EspResult<void> createInterface() override;

    /// Stops the radio.
    [[nodiscard]] boot_shell::EspResult<void> stopRadio() override;

    /// Keeps the settings in RAM and takes both roles.
    [[nodiscard]] boot_shell::EspResult<void> enterAccessPointAndStation()
        override;

    /// WPA2 with the name and passphrase of the configuration.
    [[nodiscard]] boot_shell::EspResult<void> configure(
        const setup_ap::ApConfig& config) override;

    /// Starts the radio and sets the transmit power of the board again.
    [[nodiscard]] boot_shell::EspResult<void> startRadio() override;

    /// Takes the station role alone.
    [[nodiscard]] boot_shell::EspResult<void> leaveAccessPoint() override;
};

}  // namespace setup_ap_shell
