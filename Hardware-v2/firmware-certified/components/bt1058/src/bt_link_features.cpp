// uses-cert: stamp-file GOLD 1E25-1342-FC87-007F
/// @file
/// Pairing window and A2DP state of the BT1058.

#include "bt1058/bt_link_features.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 2B6F-D1ED-88FA-D7F5
void BtLinkFeatures::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
}

// uses-cert: stamp GOLD 55C9-F091-B46C-C0AA
void BtLinkFeatures::onAnswer(const BtCommandAnswer& answer) noexcept
{
    if (answer.owner == BtCommandOwner::Audio) {
        tracker_.onAudioAnswer(answer.outcome);
    } else if (answer.owner == BtCommandOwner::Pairing) {
        pairing_.onAnswer(answer.outcome);
        pairingRefusals_ += answer.outcome == BtAnswerOutcome::Error ? 1 : 0;
    }
}

// uses-cert: stamp GOLD ADF0-304B-02FD-B12F
void BtLinkFeatures::tick(std::uint32_t nowMs) noexcept
{
    pairing_.tick(nowMs);
}

// uses-cert: stamp GOLD 67AC-DA16-9B2D-983E
void BtLinkFeatures::openPairing(std::uint32_t nowMs) noexcept
{
    pairing_.open(nowMs);
}

// uses-cert: stamp GOLD 9C90-B42E-E6F3-5CF8
void BtLinkFeatures::closePairing() noexcept { pairing_.close(); }

// uses-cert: stamp GOLD 5F63-D0A7-EDD3-69B6
void BtLinkFeatures::dropPairing() noexcept { pairing_.forget(); }

// uses-cert: stamp GOLD 2B05-C9B6-B56D-3ACB
void BtLinkFeatures::closePairingAtStart() noexcept
{
    pairing_.closeAtStart();
}

// uses-cert: stamp GOLD 8EBD-EFAD-11D4-7218
void BtLinkFeatures::markPairingSent() noexcept { pairing_.markSent(); }

// uses-cert: stamp GOLD E309-7A99-B500-93AD
void BtLinkFeatures::forgetModule() noexcept { tracker_.forgetModule(); }

// uses-cert: stamp GOLD 5D57-92E5-2820-08A7
const BtPairingWindow& BtLinkFeatures::pairing() const noexcept
{
    return pairing_;
}

// uses-cert: stamp GOLD 5B61-DDF3-941F-F700
A2dpState BtLinkFeatures::a2dp() const noexcept { return tracker_.state(); }

// uses-cert: stamp GOLD 3A53-713A-3B61-7B6D
std::uint32_t BtLinkFeatures::pairingRefusals() const noexcept
{
    return pairingRefusals_;
}

}  // namespace bt1058
