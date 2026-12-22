// uses-cert: stamp-file GOLD 5DC3-1B4B-97A3-949B
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/roam_policy.hpp"
#include "boot/wifi_roaming.hpp"
#include "core/periodic.hpp"

namespace boot {

/// Reads the link, scans only when the signal is weak, and reconnects to the
/// node the policy chooses. Reconnection after a lost link stays with the
/// reconnection policy: this service does nothing while not connected.
// uses-cert: stamp GOLD F9B1-F87C-7722-9ECC
class RoamingService final : public core::IPeriodic {
public:
    /// Uses the station and the update state, both kept by the caller.
    RoamingService(IWifiRoaming& wifi, const IOtaState& ota) noexcept;

    /// Reads the signal and moves when the policy says so.
    void tick(core::Instant<core::ms> now) override;

    /// What the roaming did so far. A query only.
    [[nodiscard]] RoamStats stats() const noexcept;

private:
    /// Keeps the nodes of the last scan fresh: a strong signal forgets them,
    /// a weak one scans again once the scan interval has passed, and never
    /// while an update runs.
    void refreshNodes(const LinkInfo& link, core::Instant<core::ms> now);

    /// Scans, keeps the nodes and the time; a failed scan is counted and
    /// leaves no node.
    void rescan(core::Instant<core::ms> now);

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
    /// Instant of the last scan; empty when the next one is due at once.
    std::optional<core::Instant<core::ms>> lastScan_{};
};

}  // namespace boot
