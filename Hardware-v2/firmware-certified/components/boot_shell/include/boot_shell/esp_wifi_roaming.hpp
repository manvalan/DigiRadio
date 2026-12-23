// uses-cert: stamp-file GOLD BE20-EB31-7CDD-1D67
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
#include "boot_shell/scan_turn.hpp"

namespace boot_shell {

/// Forwards to the seam and turns its codes into the errors of the core.
// uses-cert: stamp GOLD 772F-6D7C-4A54-D0C7
class EspWifiRoaming final : public boot::IWifiRoaming {
public:
    /// Uses the seam and the turn of the radio, which the caller keeps
    /// alive.
    EspWifiRoaming(IEspRoamingApi& api, ScanTurn& turn) noexcept;

    /// The node the station is joined to, empty when not connected.
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override;

    /// Nodes of the joined network; a failure is BootError::ScanFailed, a
    /// radio taken by another scan is BootError::ScanBusy.
    [[nodiscard]] std::expected<std::vector<boot::ApCandidate>,
                                boot::BootError>
    scan() override;

    /// Moves to the node in a turn of the radio, so that no scan is cut
    /// short: BootError::ScanBusy while another holds it, and nothing is
    /// done. A refusal is BootError::RoamFailed.
    [[nodiscard]] std::expected<void, boot::BootError> connectTo(
        const boot::Bssid& bssid) override;

    /// Drops the pin on a node; a failure is BootError::RoamFailed.
    [[nodiscard]] std::expected<void, boot::BootError> releaseNode() override;

private:
    IEspRoamingApi& api_;
    ScanTurn& turn_;
};

}  // namespace boot_shell
