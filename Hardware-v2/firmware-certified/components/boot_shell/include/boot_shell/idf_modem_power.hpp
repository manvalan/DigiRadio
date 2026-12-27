// uses-cert: stamp-file GOLD D18D-1AC1-0862-EA52
/// @file
/// The power saving of the Wi-Fi modem through ESP-IDF.
#pragma once

#include "boot/modem_power.hpp"

namespace boot_shell {

/// Reads and sets the Wi-Fi power saving with esp_wifi_get_ps and
/// esp_wifi_set_ps. Needs the Wi-Fi driver started.
// uses-cert: stamp GOLD 8AD4-E462-2E2A-B32F
class IdfModemPower final : public boot::IModemPower {
public:
    /// The saving that holds now.
    [[nodiscard]] std::expected<boot::ModemSaving, boot::BootError> saving()
        const override;

    /// Sets the saving of the modem.
    [[nodiscard]] std::expected<void, boot::BootError> setSaving(
        boot::ModemSaving saving) override;
};

}  // namespace boot_shell
