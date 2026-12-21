// uses-cert: stamp-file GOLD 7421-D8A6-9D9F-9B3B
/// @file
/// Decision to move to a stronger node of the same network.

#include "boot/roam_policy.hpp"

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 9C2C-9111-8E72-F45E
void RoamPolicy::observe(const RoamInput& input)
{
    countWeak(input.link.rssi);
    decision_.reset();
    const bool ready = weakReadings_ >= kRoamWeakReadingsRequired;
    if (input.otaActive || !ready || !pauseElapsed(input.nowMs)) {
        return;
    }
    decision_ = bestNode(input);
    if (decision_) {
        lastMoveMs_ = input.nowMs;
        hasMoved_ = true;
        weakReadings_ = 0;
    }
}

// uses-cert: stamp GOLD B121-EFF4-1FFD-6D5B
std::optional<Bssid> RoamPolicy::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 823F-123B-13F1-109A
void RoamPolicy::countWeak(std::int8_t rssi) noexcept
{
    if (rssi >= kRoamThresholdDbm) {
        weakReadings_ = 0;
    } else if (weakReadings_ < kRoamWeakReadingsRequired) {
        ++weakReadings_;
    }
}

// uses-cert: stamp GOLD E38E-424E-75B8-1DEF
bool RoamPolicy::pauseElapsed(std::uint32_t nowMs) const noexcept
{
    return !hasMoved_ || nowMs - lastMoveMs_ >= kRoamMinIntervalMs;
}

// uses-cert: stamp GOLD 6226-3859-0D62-182A
std::optional<Bssid> RoamPolicy::bestNode(const RoamInput& input) const
{
    const int needed = input.link.rssi + kRoamHysteresisDb;
    std::optional<Bssid> best;
    int bestRssi = needed - 1;
    for (const ApCandidate& node : input.candidates) {
        if (node.bssid != input.link.bssid && node.rssi > bestRssi) {
            best = node.bssid;
            bestRssi = node.rssi;
        }
    }
    return best;
}

}  // namespace boot
