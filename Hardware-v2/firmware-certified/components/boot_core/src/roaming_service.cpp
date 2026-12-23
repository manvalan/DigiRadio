// uses-cert: stamp-file GOLD 6474-C1C3-9211-9D82
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.

#include "boot/roaming_service.hpp"

#include <utility>

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 5F54-DE3C-11DB-2E4F
RoamingService::RoamingService(IWifiRoaming& wifi,
                               const IOtaState& ota,
                               WifiStatusCell& status) noexcept
    : wifi_(wifi), ota_(ota), status_(status)
{
}

// uses-cert: stamp GOLD E47C-3CBE-EF04-CD90
void RoamingService::tick(core::Instant<core::ms> now)
{
    observeLink(now);
    status_.publishRoaming(stats_);
}

// uses-cert: stamp GOLD F482-2528-37B1-A5BA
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

// uses-cert: stamp GOLD 26F6-2A18-011B-1ACF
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

// uses-cert: stamp GOLD 6F88-FA3C-0811-5C3A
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

// uses-cert: stamp GOLD 633F-81B8-3A65-35FD
bool RoamingService::scanOwed(const LinkInfo& link,
                              core::Instant<core::ms> now) const
{
    const bool due = !lastScan_ || now - *lastScan_ >= kRoamScanInterval;
    return link.rssi < kRoamThresholdDbm && due && !ota_.inProgress();
}

// uses-cert: stamp GOLD 41EE-9D62-CBA5-4242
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

// uses-cert: stamp GOLD 7AC3-D385-0AB4-4BD2
void RoamingService::forgetNodes() noexcept
{
    nodes_.clear();
    lastScan_.reset();
}

// uses-cert: stamp GOLD B53E-1304-7862-4986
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
