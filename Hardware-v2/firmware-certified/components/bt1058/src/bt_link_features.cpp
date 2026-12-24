// uses-cert: stamp-file GOLD E988-1071-79FB-F3FF
/// @file
/// Pairing window and A2DP state of the BT1058.

#include "bt1058/bt_link_features.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD EDDB-11FF-004B-638D
void BtLinkFeatures::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
}

// uses-cert: stamp GOLD DB62-E1B4-A5B3-9E59
void BtLinkFeatures::onAnswer(const BtCommandAnswer& answer) noexcept
{
    if (answer.owner == BtCommandOwner::Audio) {
        tracker_.onAudioAnswer(answer.outcome);
    } else if (answer.owner == BtCommandOwner::Pairing) {
        pairing_.onAnswer(answer.outcome);
        pairingRefusals_ += answer.outcome == BtAnswerOutcome::Error ? 1 : 0;
    }
}

// uses-cert: stamp GOLD 210C-88DC-0872-9CA5
void BtLinkFeatures::tick(core::Instant<core::ms> now, DspClock dsp) noexcept
{
    tracker_.seeDspClock(dsp);
    pairing_.tick(now);
}

// uses-cert: stamp GOLD 1018-4B70-87F4-BE9F
void BtLinkFeatures::openPairing(core::Instant<core::ms> now) noexcept
{
    pairing_.open(now);
}

// uses-cert: stamp GOLD 02CC-F9CF-0BA5-51F7
void BtLinkFeatures::dropPairing() noexcept { pairing_.forget(); }

// uses-cert: stamp GOLD 70FE-8C2D-DE9A-4CCB
void BtLinkFeatures::closePairingAtStart() noexcept
{
    pairing_.closeAtStart();
}

// uses-cert: stamp GOLD 8A06-6336-F4A6-768F
void BtLinkFeatures::markPairingSent() noexcept { pairing_.markSent(); }

// uses-cert: stamp GOLD E1AD-3891-FB21-BB8C
void BtLinkFeatures::forgetModule() noexcept { tracker_.forgetModule(); }

// uses-cert: stamp GOLD 4FF6-11C2-472F-AD7B
void BtLinkFeatures::forgetFormat() noexcept { tracker_.forgetFormat(); }

// uses-cert: stamp GOLD 937E-9C81-8847-4A01
const BtPairingWindow& BtLinkFeatures::pairing() const noexcept
{
    return pairing_;
}

// uses-cert: stamp GOLD 7296-D7EE-FE3E-60F3
const A2dpTracker& BtLinkFeatures::tracker() const noexcept
{
    return tracker_;
}

// uses-cert: stamp GOLD 214D-8CDC-7B73-AD83
std::uint32_t BtLinkFeatures::pairingRefusals() const noexcept
{
    return pairingRefusals_;
}

}  // namespace bt1058
