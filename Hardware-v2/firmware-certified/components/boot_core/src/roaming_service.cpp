// uses-cert: stamp-file GOLD D316-1B71-24A4-3487
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.

#include "boot/roaming_service.hpp"

#include <utility>

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD AE01-CBC6-47EC-9747
RoamingService::RoamingService(IWifiRoaming& wifi,
                               const IOtaState& ota) noexcept
    : wifi_(wifi), ota_(ota)
{
}

// uses-cert: stamp GOLD 1035-F996-0695-96EC
void RoamingService::tick(core::Instant<core::ms> now)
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

// uses-cert: stamp GOLD 7517-EA6A-EEC8-28D9
RoamStats RoamingService::stats() const noexcept
{
    return stats_;
}

// uses-cert: stamp GOLD 2A8A-08A9-BCE9-F539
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

// uses-cert: stamp GOLD 9A9D-B15A-8077-6FDA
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

// uses-cert: stamp GOLD 6D3A-F842-F2D7-5BEF
void RoamingService::forgetNodes() noexcept
{
    nodes_.clear();
    lastScan_.reset();
}

// uses-cert: stamp GOLD 5CFA-BC5C-77E1-19D2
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
