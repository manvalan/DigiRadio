// uses-cert: stamp-file GOLD 458F-4CD5-2F07-E1AC
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/roam_policy.hpp"
#include "boot/wifi_roaming.hpp"
#include "boot/wifi_status.hpp"
#include "core/periodic.hpp"

namespace boot {

/// Reads the link, scans only when the signal is weak, and reconnects to the
/// node the policy chooses. Reconnection after a lost link stays with the
/// reconnection policy: this service does nothing while not connected.
// uses-cert: stamp GOLD 492F-80C2-DBA2-C3A1
class RoamingService final : public core::IPeriodic {
public:
    /// Uses the station, the update state and the status cell, all kept by
    /// the caller.
    RoamingService(IWifiRoaming& wifi, const IOtaState& ota,
                   WifiStatusCell& status) noexcept;

    /// Reads the signal, moves when the policy says so, and publishes what
    /// the roaming did so far: other tasks read it from the cell only.
    void tick(core::Instant<core::ms> now) override;

private:
    /// One look at the link: nothing while not connected.
    void observeLink(core::Instant<core::ms> now);

    /// Keeps the nodes of the last scan fresh: a strong signal forgets them,
    /// a weak one scans again when a scan is owed.
    void refreshNodes(const LinkInfo& link, core::Instant<core::ms> now);

    /// A weak signal, no update running and no scan in the interval. Still
    /// true after a refresh, it means that the radio was busy: the round is
    /// skipped.
    [[nodiscard]] bool scanOwed(const LinkInfo& link,
                                core::Instant<core::ms> now) const;

    /// Scans, keeps the nodes and the time; a failed scan is counted and
    /// leaves no node. A busy radio is no failure: nothing changes.
    void rescan(core::Instant<core::ms> now);

    /// Drops the nodes, so that the next weak reading scans at once.
    void forgetNodes() noexcept;

    /// Shows the reading to the policy and moves when it says so. A move
    /// skipped because the radio is busy leaves the policy as it was: the
    /// reading does not count and no pause starts.
    void decide(const LinkInfo& link, core::Instant<core::ms> now);

    /// Asks the station to move and counts the move or its failure; a failed
    /// move gives the pinned node back. False when the radio was busy and
    /// nothing was done.
    [[nodiscard]] bool moveTo(const Bssid& bssid);

    IWifiRoaming& wifi_;
    const IOtaState& ota_;
    WifiStatusCell& status_;
    RoamPolicy policy_{};
    RoamStats stats_{0, std::nullopt};
    std::vector<ApCandidate> nodes_{};
    /// Instant of the last scan; empty when the next one is due at once.
    std::optional<core::Instant<core::ms>> lastScan_{};
};

}  // namespace boot
