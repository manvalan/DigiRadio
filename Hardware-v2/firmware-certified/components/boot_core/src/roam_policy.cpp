// uses-cert: stamp-file GOLD 348E-1703-DBD3-AC3D
/// @file
/// Decision to move to a stronger node of the same network.

#include "boot/roam_policy.hpp"

#include "boot/wifi_roam_constants.hpp"
#include "core/levels.hpp"

namespace boot {

// uses-cert: stamp GOLD 154E-470E-CAD1-0AA1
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

// uses-cert: stamp GOLD 1BBD-34F5-D904-88ED
std::optional<Bssid> RoamPolicy::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 5505-D1DA-588C-56F3
void RoamPolicy::countWeak(core::Level<core::dBm> rssi) noexcept
{
    if (rssi >= kRoamThresholdDbm) {
        weakReadings_ = 0;
    } else if (weakReadings_ < kRoamWeakReadingsRequired) {
        ++weakReadings_;
    }
}

// uses-cert: stamp GOLD 306C-7A02-4F8D-FCF7
bool RoamPolicy::pauseElapsed(core::Instant<core::ms> now) const noexcept
{
    return !lastMove_ || now - *lastMove_ >= kRoamMinInterval;
}

// uses-cert: stamp GOLD B873-BDDB-4860-837E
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
