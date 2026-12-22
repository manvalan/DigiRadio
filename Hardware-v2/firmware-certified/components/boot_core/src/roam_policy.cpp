// uses-cert: stamp-file GOLD DA34-AE88-62F3-7EB5
/// @file
/// Decision to move to a stronger node of the same network.

#include "boot/roam_policy.hpp"

#include "boot/wifi_roam_constants.hpp"
#include "core/levels.hpp"

namespace boot {

// uses-cert: stamp GOLD 6014-1BBD-7660-C197
void RoamPolicy::observe(const RoamInput& input)
{
    countWeak(input.link.rssi);
    decision_.reset();
    const bool ready = weakReadings_ >= kRoamWeakReadingsRequired;
    if (input.otaActive || !ready || !pauseElapsed(input.now)) {
        return;
    }
    decision_ = bestNode(input);
    if (decision_) {
        lastMove_ = input.now;
        weakReadings_ = 0;
    }
}

// uses-cert: stamp GOLD 6785-3156-534A-335A
std::optional<Bssid> RoamPolicy::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD A42E-01F4-DA17-C2E2
void RoamPolicy::countWeak(core::Level<core::dBm> rssi) noexcept
{
    if (rssi >= kRoamThresholdDbm) {
        weakReadings_ = 0;
    } else if (weakReadings_ < kRoamWeakReadingsRequired) {
        ++weakReadings_;
    }
}

// uses-cert: stamp GOLD 6AB8-8878-0CC9-BDDD
bool RoamPolicy::pauseElapsed(core::Instant<core::ms> now) const noexcept
{
    return !lastMove_ || now - *lastMove_ >= kRoamMinInterval;
}

// uses-cert: stamp GOLD F9FC-8300-B1DD-BEEA
std::optional<Bssid> RoamPolicy::bestNode(const RoamInput& input) const
{
    const core::Level<core::dBm> needed =
        core::shifted(input.link.rssi, kRoamHysteresisDb);
    std::optional<Bssid> best;
    core::Level<core::dBm> bestRssi = needed;
    for (const ApCandidate& node : input.candidates) {
        const bool beats =
            best ? node.rssi > bestRssi : node.rssi >= needed;
        if (node.bssid != input.link.bssid && beats) {
            best = node.bssid;
            bestRssi = node.rssi;
        }
    }
    return best;
}

}  // namespace boot
