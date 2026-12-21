// uses-cert: stamp-file GOLD D984-A17E-2427-1DEB
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/periodic.hpp"
#include "boot/roam_policy.hpp"
#include "boot/wifi_roaming.hpp"

namespace boot {

/// Reads the link, scans only when the signal is weak, and reconnects to the
/// node the policy chooses. Reconnection after a lost link stays with the
/// reconnection policy: this service does nothing while not connected.
// uses-cert: stamp GOLD 54A2-FB30-C587-27A8
class RoamingService final : public IPeriodic {
public:
    /// Uses the station and the update state, both kept by the caller.
    RoamingService(IWifiRoaming& wifi, const IOtaState& ota) noexcept;

    /// Reads the signal and moves when the policy says so.
    void tick(std::uint32_t nowMs) override;

    /// What the roaming did so far. A query only.
    [[nodiscard]] RoamStats stats() const noexcept;

private:
    /// Keeps the nodes of the last scan fresh: a strong signal forgets them,
    /// a weak one scans again once the scan interval has passed, and never
    /// while an update runs.
    void refreshNodes(const LinkInfo& link, std::uint32_t nowMs);

    /// Scans, keeps the nodes and the time; a failed scan is counted and
    /// leaves no node.
    void rescan(std::uint32_t nowMs);

    /// Drops the nodes, so that the next weak reading scans at once.
    void forgetNodes() noexcept;

    /// Asks the station to move and counts the move or its failure; a failed
    /// move gives the pinned node back.
    void moveTo(const Bssid& bssid);

    IWifiRoaming& wifi_;
    const IOtaState& ota_;
    RoamPolicy policy_{};
    RoamStats stats_{0, std::nullopt};
    std::vector<ApCandidate> nodes_{};
    std::uint32_t lastScanMs_{0};
    bool hasScanned_{false};
};

}  // namespace boot
