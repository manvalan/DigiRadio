// uses-cert: stamp-file GOLD 9893-B4FA-D10A-8F03
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.

#include "boot/roaming_service.hpp"

#include <utility>

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 9AFE-6FFE-3EC3-0BDD
RoamingService::RoamingService(IWifiRoaming& wifi,
                               const IOtaState& ota) noexcept
    : wifi_(wifi), ota_(ota)
{
}

// uses-cert: stamp GOLD 3474-50D5-B2D1-0869
void RoamingService::tick(std::uint32_t nowMs)
{
    const std::optional<LinkInfo> link = wifi_.linkInfo();
    if (!link) {
        return;
    }
    refreshNodes(*link, nowMs);
    policy_.observe(RoamInput{*link, nodes_, nowMs, ota_.inProgress()});
    if (const auto target = policy_.decision()) {
        moveTo(*target);
    }
}

// uses-cert: stamp GOLD C3DE-C999-86AA-EE5F
RoamStats RoamingService::stats() const noexcept
{
    return stats_;
}

// uses-cert: stamp GOLD B03B-9F61-CD00-E55B
void RoamingService::refreshNodes(const LinkInfo& link, std::uint32_t nowMs)
{
    if (link.rssi >= kRoamThresholdDbm) {
        forgetNodes();
        return;
    }
    const bool due = !hasScanned_ || nowMs - lastScanMs_ >= kRoamScanIntervalMs;
    if (due && !ota_.inProgress()) {
        rescan(nowMs);
    }
}

// uses-cert: stamp GOLD DC22-2107-5707-4474
void RoamingService::rescan(std::uint32_t nowMs)
{
    hasScanned_ = true;
    lastScanMs_ = nowMs;
    auto found = wifi_.scan();
    if (!found) {
        stats_.lastError = found.error();
        nodes_.clear();
        return;
    }
    nodes_ = *std::move(found);
}

// uses-cert: stamp GOLD 3598-EC35-833D-D52B
void RoamingService::forgetNodes() noexcept
{
    nodes_.clear();
    hasScanned_ = false;
}

// uses-cert: stamp GOLD 1D73-0670-02AD-3A8A
void RoamingService::moveTo(const Bssid& bssid)
{
    const auto moved = wifi_.connectTo(bssid);
    if (!moved) {
        stats_.lastError = moved.error();
        if (const auto freed = wifi_.releaseNode(); !freed) {
            stats_.lastError = freed.error();
        }
        return;
    }
    ++stats_.moves;
    forgetNodes();
}

}  // namespace boot
