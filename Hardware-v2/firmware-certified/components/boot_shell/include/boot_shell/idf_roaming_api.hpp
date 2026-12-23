// uses-cert: stamp-file GOLD B46E-12EC-7334-E500
/// @file
/// ESP-IDF forwarders of the roaming seam: link, scan and move.
#pragma once

#include <optional>
#include <semaphore>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_roaming_api.hpp"
#include "boot_shell/idf_roam_scan_api.hpp"
#include "boot_shell/roam_scanner.hpp"

namespace boot_shell {

/// Reads the link and scans and moves the station through ESP-IDF.
// uses-cert: stamp GOLD 074E-4B7D-C1C7-7B7E
class IdfRoamingApi final : public IEspRoamingApi {
public:
    /// The turn of the radio scan, shared with every other scan, must
    /// outlive the seam.
    explicit IdfRoamingApi(std::binary_semaphore& scanTurn) noexcept;

    /// The node the station is joined to, empty when not connected.
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override;

    /// Scans every channel for the network the station is joined to,
    /// without blocking past kRoamScanTimeLimit.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>>
    scanJoinedNetwork() override;

    /// Reconnects the station to the given node of the same network.
    [[nodiscard]] EspResult<void> joinNode(const boot::Bssid& bssid) override;

    /// Drops the pin on a node, so that a join may pick any node.
    [[nodiscard]] EspResult<void> releaseNode() override;

private:
    IdfRoamScanApi scanRadio_;
    RoamScanner scanner_;
};

}  // namespace boot_shell
