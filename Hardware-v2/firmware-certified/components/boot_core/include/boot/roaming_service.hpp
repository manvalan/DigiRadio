// uses-cert: stamp-file GOLD 61B7-A8CD-CE7C-6961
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

/// What the roaming did so far, for the health card.
// uses-cert: stamp GOLD 995E-2EFA-F48E-4CE0
struct RoamStats {
    /// Moves to another node that were requested.
    std::uint32_t moves;
    /// Last failure of a scan or of a move, empty when none failed.
    std::optional<BootError> lastError;
};

/// Reads the link, scans only when the signal is weak, and reconnects to the
/// node the policy chooses. Reconnection after a lost link stays with the
/// reconnection policy: this service does nothing while not connected.
// uses-cert: stamp GOLD 030C-23DC-50AA-5A5A
class RoamingService final : public IPeriodic {
public:
    /// Uses the station and the update state, both kept by the caller.
    RoamingService(IWifiRoaming& wifi, const IOtaState& ota) noexcept;

    /// Reads the signal and moves when the policy says so.
    void tick(std::uint32_t nowMs) override;

    /// What the roaming did so far. A query only.
    [[nodiscard]] RoamStats stats() const noexcept;

private:
    /// Nodes seen by a scan, taken only when the signal is weak and no
    /// update is running; a failed scan is counted and gives no node.
    [[nodiscard]] std::vector<ApCandidate> candidatesFor(const LinkInfo& link);

    /// Asks the station to move and counts the move or its failure.
    void moveTo(const Bssid& bssid);

    IWifiRoaming& wifi_;
    const IOtaState& ota_;
    RoamPolicy policy_{};
    RoamStats stats_{0, std::nullopt};
};

}  // namespace boot
