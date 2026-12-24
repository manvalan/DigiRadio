// uses-cert: stamp-file GOLD 3A34-40D6-36EA-8496
/// @file
/// Seam over the ESP-IDF calls that read the link and move the station.
#pragma once

#include <optional>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The calls of the roaming, one for each ESP-IDF operation it needs.
// uses-cert: stamp GOLD 8FCA-0D27-40CF-A089
class IEspRoamingApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRoamingApi() = default;

    /// The node the station is joined to, empty when not connected.
    [[nodiscard]] virtual std::optional<boot::LinkInfo> linkInfo() const = 0;

    /// Scans every channel for the network the station is joined to.
    [[nodiscard]] virtual EspResult<std::vector<boot::ApCandidate>>
    scanJoinedNetwork() = 0;

    /// Reconnects the station to the given node of the same network.
    [[nodiscard]] virtual EspResult<void> joinNode(
        const boot::Bssid& bssid) = 0;

    /// Drops the pin on a node, so that a join may pick any node.
    [[nodiscard]] virtual EspResult<void> releaseNode() = 0;
};

}  // namespace boot_shell
