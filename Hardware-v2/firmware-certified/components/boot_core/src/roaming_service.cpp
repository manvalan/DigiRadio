// uses-cert: stamp-file GOLD BBE9-10F2-2167-8B54
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.

#include "boot/roaming_service.hpp"

#include <utility>

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 0326-E316-6C3A-AA65
RoamingService::RoamingService(IWifiRoaming& wifi,
                               const IOtaState& ota,
                               WifiStatusCell& status) noexcept
    : wifi_(wifi), ota_(ota), status_(status)
{
}

// uses-cert: stamp GOLD 17E4-17FB-B6C2-6E84
void RoamingService::tick(core::Instant<core::ms> now)
{
    observeLink(now);
    status_.publishRoaming(stats_);
}

// uses-cert: stamp GOLD 13FD-D102-1235-E8AF
void RoamingService::observeLink(core::Instant<core::ms> now)
{
    const std::optional<LinkInfo> link = wifi_.linkInfo();
    if (!link) {
        return;
    }
    refreshNodes(*link, now);
    if (scanOwed(*link, now)) {
        return;
    }
    decide(*link, now);
}

// uses-cert: stamp GOLD E973-16B0-1156-0DF0
void RoamingService::decide(const LinkInfo& link,
                            core::Instant<core::ms> now)
{
    RoamPolicy next = policy_;
    next.observe(RoamInput{link, nodes_, now, ota_.inProgress()});
    const auto target = next.decision();
    if (target && !moveTo(*target)) {
        return;
    }
    policy_ = next;
}

// uses-cert: stamp GOLD 6D2C-9F14-16A9-13D3
void RoamingService::refreshNodes(const LinkInfo& link,
                                  core::Instant<core::ms> now)
{
    if (link.rssi >= kRoamThresholdDbm) {
        forgetNodes();
        return;
    }
    if (scanOwed(link, now)) {
        rescan(now);
    }
}

// uses-cert: stamp GOLD B9AB-2CFC-FB65-3FA2
bool RoamingService::scanOwed(const LinkInfo& link,
                              core::Instant<core::ms> now) const
{
    const bool due = !lastScan_ || now - *lastScan_ >= kRoamScanInterval;
    return link.rssi < kRoamThresholdDbm && due && !ota_.inProgress();
}

// uses-cert: stamp GOLD 322D-D891-FA90-DBF6
void RoamingService::rescan(core::Instant<core::ms> now)
{
    auto found = wifi_.scan();
    if (!found && found.error() == BootError::ScanBusy) {
        return;
    }
    lastScan_ = now;
    if (!found) {
        stats_.lastError = found.error();
        nodes_.clear();
        return;
    }
    nodes_ = *std::move(found);
}

// uses-cert: stamp GOLD 7E03-EC96-47F5-93A0
void RoamingService::forgetNodes() noexcept
{
    nodes_.clear();
    lastScan_.reset();
}

// uses-cert: stamp GOLD DF0B-78E1-E1C5-2FA9
bool RoamingService::moveTo(const Bssid& bssid)
{
    const auto moved = wifi_.connectTo(bssid);
    if (!moved && moved.error() == BootError::ScanBusy) {
        return false;
    }
    if (!moved) {
        stats_.lastError = moved.error();
        if (const auto freed = wifi_.releaseNode(); !freed) {
            stats_.lastError = freed.error();
        }
        return true;
    }
    ++stats_.moves;
    forgetNodes();
    return true;
}

}  // namespace boot
