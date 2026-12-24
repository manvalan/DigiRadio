// uses-cert: stamp-file GOLD 86AB-DAA2-B86E-5A11
/// @file
/// Pairing window and A2DP state of the BT1058.

#include "bt1058/bt_link_features.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 0B9A-0C53-B7F3-1D9F
void BtLinkFeatures::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
}

// uses-cert: stamp GOLD 11E9-01C3-D3DA-39BE
void BtLinkFeatures::onAnswer(const BtCommandAnswer& answer) noexcept
{
    if (answer.owner == BtCommandOwner::Audio) {
        tracker_.onAudioAnswer(answer.outcome);
    } else if (answer.owner == BtCommandOwner::Pairing) {
        pairing_.onAnswer(answer.outcome);
        pairingRefusals_ += answer.outcome == BtAnswerOutcome::Error ? 1 : 0;
    }
}

// uses-cert: stamp GOLD 977F-7A13-8EC2-A7BE
void BtLinkFeatures::tick(core::Instant<core::ms> now, DspClock dsp) noexcept
{
    tracker_.seeDspClock(dsp);
    pairing_.tick(now);
}

// uses-cert: stamp GOLD 46CE-C1FE-02DB-1B88
void BtLinkFeatures::openPairing(core::Instant<core::ms> now) noexcept
{
    pairing_.open(now);
}

// uses-cert: stamp GOLD F42C-4646-8A45-3BC4
void BtLinkFeatures::dropPairing() noexcept { pairing_.forget(); }

// uses-cert: stamp GOLD 0FAC-467C-1069-B9EC
void BtLinkFeatures::closePairingAtStart() noexcept
{
    pairing_.closeAtStart();
}

// uses-cert: stamp GOLD B0DE-B163-CA3E-E893
void BtLinkFeatures::markPairingSent() noexcept { pairing_.markSent(); }

// uses-cert: stamp GOLD 8FA0-47B7-119B-6D3B
void BtLinkFeatures::forgetModule() noexcept { tracker_.forgetModule(); }

// uses-cert: stamp GOLD 2189-4C8D-4ECA-268A
void BtLinkFeatures::forgetFormat() noexcept { tracker_.forgetFormat(); }

// uses-cert: stamp GOLD 0990-CBCA-4A83-1BEA
const BtPairingWindow& BtLinkFeatures::pairing() const noexcept
{
    return pairing_;
}

// uses-cert: stamp GOLD 779C-D9F2-2B76-6638
const A2dpTracker& BtLinkFeatures::tracker() const noexcept
{
    return tracker_;
}

// uses-cert: stamp GOLD 75CB-2D07-801A-4889
std::uint32_t BtLinkFeatures::pairingRefusals() const noexcept
{
    return pairingRefusals_;
}

}  // namespace bt1058
