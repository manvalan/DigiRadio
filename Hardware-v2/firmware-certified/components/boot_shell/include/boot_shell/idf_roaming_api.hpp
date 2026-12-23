// uses-cert: stamp-file GOLD 58A0-7F94-BAFE-AE8E
/// @file
/// ESP-IDF forwarders of the roaming seam: link, scan and move.
#pragma once

#include <optional>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_roaming_api.hpp"
#include "boot_shell/idf_roam_scan_api.hpp"
#include "boot_shell/roam_scanner.hpp"
#include "boot_shell/scan_done_listener.hpp"

namespace boot_shell {

/// Reads the link and scans and moves the station through ESP-IDF.
// uses-cert: stamp GOLD 6D0F-D6EF-6686-C54F
class IdfRoamingApi final : public IEspRoamingApi {
public:
    /// What every user of the radio scan shares must outlive the seam.
    explicit IdfRoamingApi(SharedScan& shared) noexcept;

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
