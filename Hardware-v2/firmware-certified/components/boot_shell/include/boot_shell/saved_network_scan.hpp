// uses-cert: stamp-file GOLD 8FA0-47EE-F4D7-9D4D
/// @file
/// The scan for each saved network while the station has no link, and the
/// choice among those heard.
#pragma once

#include <optional>
#include <vector>

#include "boot/join_plan.hpp"
#include "boot/network_chooser.hpp"
#include "boot/saved_network.hpp"
#include "boot/saved_networks.hpp"
#include "boot_shell/roam_scanner.hpp"

namespace boot_shell {

/// What the scan of the saved networks works over. All must outlive it.
// uses-cert: stamp GOLD F9AB-F017-DDB6-855E
struct SavedScanParts {
    /// The stored networks, and the one in use.
    boot::SavedNetworks& saved;
    /// Scans in the turn of the radio.
    RoamScanner& scanner;
    /// Whether a scan may run now.
    const boot::IScanPermit& permit;
};

/// Scans once for each saved network and selects the one to join. With one
/// network saved there is nothing to choose and nothing is scanned. While a
/// scan is not allowed, or the radio is taken, nothing changes.
// uses-cert: stamp GOLD C065-AE2E-6911-E51E
class SavedNetworkScan final : public boot::IJoinPlan {
public:
    /// Works over the parts.
    explicit SavedNetworkScan(const SavedScanParts& parts) noexcept;

    /// Remembers why a join failed, for the choice.
    void noteFailure(const boot::JoinFailure& failure) override;

    /// Reads the saved networks, scans and selects.
    void survey() override;

    /// The network selected by the last survey.
    [[nodiscard]] std::optional<boot::WifiCredentials> choice()
        const override;

private:
    /// The networks heard; empty when the scan could not be completed.
    [[nodiscard]] std::optional<std::vector<boot::HeardNetwork>> listen();

    /// Scans for one network and adds it when heard. False when the scan
    /// could not run.
    [[nodiscard]] bool hear(const boot::SavedNetwork& network,
                            std::vector<boot::HeardNetwork>& heard);

    void select(const std::vector<boot::HeardNetwork>& heard);

    SavedScanParts parts_;
    boot::NetworkChooser chooser_;
    std::optional<boot::WifiCredentials> choice_;
};

}  // namespace boot_shell
