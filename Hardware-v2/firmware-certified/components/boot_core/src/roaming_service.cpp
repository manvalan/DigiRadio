// uses-cert: stamp-file GOLD 0B88-7D8B-1A7B-0C8F
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.

#include "boot/roaming_service.hpp"

#include <utility>

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD EC7B-6D85-1423-AA77
RoamingService::RoamingService(IWifiRoaming& wifi,
                               const IOtaState& ota,
                               WifiStatusCell& status) noexcept
    : wifi_(wifi), ota_(ota), status_(status)
{
}

// uses-cert: stamp GOLD D94A-BF72-9296-A8A4
void RoamingService::tick(core::Instant<core::ms> now)
{
    observeLink(now);
    status_.publishRoaming(stats_);
}

// uses-cert: stamp GOLD F43C-75F2-A1EA-F008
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
    policy_.observe(RoamInput{*link, nodes_, now, ota_.inProgress()});
    if (const auto target = policy_.decision()) {
        moveTo(*target);
    }
}

// uses-cert: stamp GOLD 5416-5027-2F37-4B58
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

// uses-cert: stamp GOLD C054-57FE-0B6D-9765
bool RoamingService::scanOwed(const LinkInfo& link,
                              core::Instant<core::ms> now) const
{
    const bool due = !lastScan_ || now - *lastScan_ >= kRoamScanInterval;
    return link.rssi < kRoamThresholdDbm && due && !ota_.inProgress();
}

// uses-cert: stamp GOLD EE0E-E2EB-D7E7-0BD9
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

// uses-cert: stamp GOLD 8547-15B7-E03B-8993
void RoamingService::forgetNodes() noexcept
{
    nodes_.clear();
    lastScan_.reset();
}

// uses-cert: stamp GOLD 9CEB-5CE0-807C-5A69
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
