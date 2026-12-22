// uses-cert: stamp-file GOLD 0DD5-46CE-33A2-3072
/// @file
/// Pairing window and A2DP state of the BT1058.

#include "bt1058/bt_link_features.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 2A4A-75D4-4808-FCC8
void BtLinkFeatures::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
}

// uses-cert: stamp GOLD 0CC4-B8FD-FE4B-D9FA
void BtLinkFeatures::onAnswer(const BtCommandAnswer& answer) noexcept
{
    if (answer.owner == BtCommandOwner::Audio) {
        tracker_.onAudioAnswer(answer.outcome);
    } else if (answer.owner == BtCommandOwner::Pairing) {
        pairing_.onAnswer(answer.outcome);
        pairingRefusals_ += answer.outcome == BtAnswerOutcome::Error ? 1 : 0;
    }
}

// uses-cert: stamp GOLD 59AA-6D77-8DB8-CEC3
void BtLinkFeatures::tick(core::Instant<core::ms> now) noexcept
{
    pairing_.tick(now);
}

// uses-cert: stamp GOLD 7C9D-348B-A221-C03D
void BtLinkFeatures::openPairing(core::Instant<core::ms> now) noexcept
{
    pairing_.open(now);
}

// uses-cert: stamp GOLD 4A61-4A90-171E-0A4B
void BtLinkFeatures::closePairing() noexcept { pairing_.close(); }

// uses-cert: stamp GOLD 8E17-CDED-E50D-C1AD
void BtLinkFeatures::dropPairing() noexcept { pairing_.forget(); }

// uses-cert: stamp GOLD AC46-1362-4A4E-A502
void BtLinkFeatures::closePairingAtStart() noexcept
{
    pairing_.closeAtStart();
}

// uses-cert: stamp GOLD CDB0-6E95-2DFF-2CAC
void BtLinkFeatures::markPairingSent() noexcept { pairing_.markSent(); }

// uses-cert: stamp GOLD E665-0BDD-3039-E6F6
void BtLinkFeatures::forgetModule() noexcept { tracker_.forgetModule(); }

// uses-cert: stamp GOLD F14C-0DB5-DED0-9724
const BtPairingWindow& BtLinkFeatures::pairing() const noexcept
{
    return pairing_;
}

// uses-cert: stamp GOLD A7DB-C057-0E82-6F0B
A2dpState BtLinkFeatures::a2dp() const noexcept { return tracker_.state(); }

// uses-cert: stamp GOLD 7BC9-4AC4-D1D4-216C
std::uint32_t BtLinkFeatures::pairingRefusals() const noexcept
{
    return pairingRefusals_;
}

}  // namespace bt1058
