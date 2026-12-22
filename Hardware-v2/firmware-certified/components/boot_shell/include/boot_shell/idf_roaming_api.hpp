// uses-cert: stamp-file GOLD C317-B606-B48F-A9F3
/// @file
/// ESP-IDF forwarders of the roaming seam: link, scan and move.
#pragma once

#include <optional>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_roaming_api.hpp"

namespace boot_shell {

/// Reads the link and scans and moves the station through ESP-IDF.
// uses-cert: stamp GOLD 7704-B38C-20F7-6BD7
class IdfRoamingApi final : public IEspRoamingApi {
public:
    /// The node the station is joined to, empty when not connected.
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override;

    /// Scans every channel for the network the station is joined to.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>>
    scanJoinedNetwork() override;

    /// Reconnects the station to the given node of the same network.
    [[nodiscard]] EspResult<void> joinNode(const boot::Bssid& bssid) override;

    /// Drops the pin on a node, so that a join may pick any node.
    [[nodiscard]] EspResult<void> releaseNode() override;
};

}  // namespace boot_shell
