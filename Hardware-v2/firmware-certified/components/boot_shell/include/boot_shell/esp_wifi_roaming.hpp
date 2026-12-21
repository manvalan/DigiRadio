// uses-cert: stamp-file GOLD B551-7FFC-A026-1BEA
/// @file
/// The roaming interface of the core over the ESP-IDF seam.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/roam_types.hpp"
#include "boot/wifi_roaming.hpp"
#include "boot_shell/esp_roaming_api.hpp"

namespace boot_shell {

/// Forwards to the seam and turns its codes into the errors of the core.
// uses-cert: stamp GOLD 76A0-6E02-41F9-F1B1
class EspWifiRoaming final : public boot::IWifiRoaming {
public:
    /// Uses the seam, which the caller keeps alive.
    explicit EspWifiRoaming(IEspRoamingApi& api) noexcept;

    /// The node the station is joined to, empty when not connected.
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override;

    /// Nodes of the joined network; a failure is BootError::ScanFailed.
    [[nodiscard]] std::expected<std::vector<boot::ApCandidate>,
                                boot::BootError>
    scan() override;

    /// Moves to the node; a failure is BootError::RoamFailed.
    [[nodiscard]] std::expected<void, boot::BootError> connectTo(
        const boot::Bssid& bssid) override;

private:
    IEspRoamingApi& api_;
};

}  // namespace boot_shell
