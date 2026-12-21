// uses-cert: stamp-file GOLD 612F-090B-0289-332A
/// @file
/// Periodic look at the Wi-Fi signal that moves the station to a better node.

#include "boot/roaming_service.hpp"

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 7F0F-A511-E4E5-78BD
RoamingService::RoamingService(IWifiRoaming& wifi,
                               const IOtaState& ota) noexcept
    : wifi_(wifi), ota_(ota)
{
}

// uses-cert: stamp GOLD DC92-1355-5C63-F176
void RoamingService::tick(std::uint32_t nowMs)
{
    const std::optional<LinkInfo> link = wifi_.linkInfo();
    if (!link) {
        return;
    }
    const std::vector<ApCandidate> nodes = candidatesFor(*link);
    policy_.observe(RoamInput{*link, nodes, nowMs, ota_.inProgress()});
    if (const auto target = policy_.decision()) {
        moveTo(*target);
    }
}

// uses-cert: stamp GOLD FF09-4BCE-CD0A-47A5
RoamStats RoamingService::stats() const noexcept
{
    return stats_;
}

// uses-cert: stamp GOLD 4633-E2E2-EECD-7CEB
std::vector<ApCandidate> RoamingService::candidatesFor(const LinkInfo& link)
{
    if (link.rssi >= kRoamThresholdDbm || ota_.inProgress()) {
        return {};
    }
    auto found = wifi_.scan();
    if (!found) {
        stats_.lastError = found.error();
        return {};
    }
    return *found;
}

// uses-cert: stamp GOLD 87DD-64A6-F83A-75ED
void RoamingService::moveTo(const Bssid& bssid)
{
    const auto moved = wifi_.connectTo(bssid);
    if (!moved) {
        stats_.lastError = moved.error();
        return;
    }
    ++stats_.moves;
}

}  // namespace boot
