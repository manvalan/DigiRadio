// uses-cert: stamp-file GOLD 02FD-A2A6-EF83-AB49
/// @file
/// Pairing window and A2DP state of the BT1058.

#include "bt1058/bt_link_features.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD BFF1-6F4F-D47A-AD88
void BtLinkFeatures::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
}

// uses-cert: stamp GOLD B3C4-D7E5-EF9C-6B9B
void BtLinkFeatures::onAnswer(const BtCommandAnswer& answer) noexcept
{
    if (answer.owner == BtCommandOwner::Audio) {
        tracker_.onAudioAnswer(answer.outcome);
    } else if (answer.owner == BtCommandOwner::Pairing) {
        pairing_.onAnswer(answer.outcome);
        pairingRefusals_ += answer.outcome == BtAnswerOutcome::Error ? 1 : 0;
    }
}

// uses-cert: stamp GOLD 9497-299D-F19E-BD0C
void BtLinkFeatures::tick(core::Instant<core::ms> now, DspClock dsp) noexcept
{
    tracker_.seeDspClock(dsp);
    pairing_.tick(now);
}

// uses-cert: stamp GOLD 88E1-4080-AF42-BD73
void BtLinkFeatures::openPairing(core::Instant<core::ms> now) noexcept
{
    pairing_.open(now);
}

// uses-cert: stamp GOLD 21AA-5BAC-D8B6-B7B9
void BtLinkFeatures::closePairing() noexcept { pairing_.close(); }

// uses-cert: stamp GOLD D17C-73CB-F12A-50D5
void BtLinkFeatures::dropPairing() noexcept { pairing_.forget(); }

// uses-cert: stamp GOLD B400-D1A5-2471-7128
void BtLinkFeatures::closePairingAtStart() noexcept
{
    pairing_.closeAtStart();
}

// uses-cert: stamp GOLD 490E-CC5C-DF2B-9D8F
void BtLinkFeatures::markPairingSent() noexcept { pairing_.markSent(); }

// uses-cert: stamp GOLD 19AC-DC2F-9FE7-83DA
void BtLinkFeatures::forgetModule() noexcept { tracker_.forgetModule(); }

// uses-cert: stamp GOLD 2ADF-EF7D-72DD-DF63
const BtPairingWindow& BtLinkFeatures::pairing() const noexcept
{
    return pairing_;
}

// uses-cert: stamp GOLD A9E5-5B1B-80AF-1ACB
const A2dpTracker& BtLinkFeatures::tracker() const noexcept
{
    return tracker_;
}

// uses-cert: stamp GOLD C582-3256-2FF2-90D7
std::uint32_t BtLinkFeatures::pairingRefusals() const noexcept
{
    return pairingRefusals_;
}

}  // namespace bt1058
