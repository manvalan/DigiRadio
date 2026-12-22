// uses-cert: stamp-file GOLD 3A79-1235-4408-60B4
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.

#include "boot/roaming_service.hpp"

#include <utility>

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 3E10-BBDC-5539-2160
RoamingService::RoamingService(IWifiRoaming& wifi,
                               const IOtaState& ota,
                               WifiStatusCell& status) noexcept
    : wifi_(wifi), ota_(ota), status_(status)
{
}

// uses-cert: stamp GOLD 810F-83E9-D4C6-66F8
void RoamingService::tick(core::Instant<core::ms> now)
{
    observeLink(now);
    status_.publishRoaming(stats_);
}

// uses-cert: stamp GOLD 6D4D-14E9-467B-9844
void RoamingService::observeLink(core::Instant<core::ms> now)
{
    const std::optional<LinkInfo> link = wifi_.linkInfo();
    if (!link) {
        return;
    }
    refreshNodes(*link, now);
    policy_.observe(RoamInput{*link, nodes_, now, ota_.inProgress()});
    if (const auto target = policy_.decision()) {
        moveTo(*target);
    }
}

// uses-cert: stamp GOLD 0EAF-681F-DD0C-7D18
void RoamingService::refreshNodes(const LinkInfo& link,
                                  core::Instant<core::ms> now)
{
    if (link.rssi >= kRoamThresholdDbm) {
        forgetNodes();
        return;
    }
    const bool due = !lastScan_ || now - *lastScan_ >= kRoamScanInterval;
    if (due && !ota_.inProgress()) {
        rescan(now);
    }
}

// uses-cert: stamp GOLD 1879-55A4-F08E-C900
void RoamingService::rescan(core::Instant<core::ms> now)
{
    lastScan_ = now;
    auto found = wifi_.scan();
    if (!found) {
        stats_.lastError = found.error();
        nodes_.clear();
        return;
    }
    nodes_ = *std::move(found);
}

// uses-cert: stamp GOLD 3B51-77EE-AD37-455E
void RoamingService::forgetNodes() noexcept
{
    nodes_.clear();
    lastScan_.reset();
}

// uses-cert: stamp GOLD 3431-70A1-CC42-C940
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
