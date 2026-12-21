// uses-cert: stamp-file GOLD 27DE-49CE-5427-73DC
/// @file
/// ESP-IDF forwarders of the roaming seam: link, scan and move.
#pragma once

#include <optional>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_roaming_api.hpp"

namespace boot_shell {

/// Reads the link and scans and moves the station through ESP-IDF.
// uses-cert: stamp GOLD 4D02-7EE1-449B-12AB
class IdfRoamingApi final : public IEspRoamingApi {
public:
    /// The node the station is joined to, empty when not connected.
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override;

    /// Scans every channel for the network the station is joined to.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>>
    scanJoinedNetwork() override;

    /// Reconnects the station to the given node of the same network.
    [[nodiscard]] EspResult<void> joinNode(const boot::Bssid& bssid) override;
};

}  // namespace boot_shell
