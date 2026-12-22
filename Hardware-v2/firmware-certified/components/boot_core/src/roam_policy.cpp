// uses-cert: stamp-file GOLD E26A-CD2E-754D-1D17
/// @file
/// Decision to move to a stronger node of the same network.

#include "boot/roam_policy.hpp"

#include "boot/wifi_roam_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD B013-7770-979A-CD4A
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

// uses-cert: stamp GOLD E3DA-94BA-856E-D287
std::optional<Bssid> RoamPolicy::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 1CDA-E015-7450-4FBA
void RoamPolicy::countWeak(std::int8_t rssi) noexcept
{
    if (rssi >= kRoamThresholdDbm) {
        weakReadings_ = 0;
    } else if (weakReadings_ < kRoamWeakReadingsRequired) {
        ++weakReadings_;
    }
}

// uses-cert: stamp GOLD 9801-65AE-DB8C-8BD1
bool RoamPolicy::pauseElapsed(core::Instant<core::ms> now) const noexcept
{
    return !lastMove_ || now - *lastMove_ >= kRoamMinInterval;
}

// uses-cert: stamp GOLD FA16-31DE-5A37-A1B0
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
