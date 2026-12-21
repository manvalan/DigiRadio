// uses-cert: stamp-file GOLD 2B45-8FFD-C7FE-52FC
/// @file
/// Pairing window and A2DP state of the BT1058.

#include "bt1058/bt_link_features.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD C0FE-CE46-8665-55CA
void BtLinkFeatures::onEvent(const BtEvent& event) noexcept
{
    tracker_.onEvent(event);
}

// uses-cert: stamp GOLD 193A-1456-D7E8-DF96
void BtLinkFeatures::onAnswer(const BtCommandAnswer& answer) noexcept
{
    if (answer.owner == BtCommandOwner::Audio) {
        tracker_.onAudioAnswer(answer.outcome);
    } else if (answer.owner == BtCommandOwner::Pairing &&
               answer.outcome == BtAnswerOutcome::Error) {
        ++pairingRefusals_;
    }
}

// uses-cert: stamp GOLD 592C-E2B5-F94C-DA1A
void BtLinkFeatures::tick(std::uint32_t nowMs) noexcept
{
    pairing_.tick(nowMs);
}

// uses-cert: stamp GOLD CA0B-3DB3-B9FC-BB68
void BtLinkFeatures::openPairing(std::uint32_t nowMs) noexcept
{
    pairing_.open(nowMs);
}

// uses-cert: stamp GOLD F200-5163-0A1A-DA01
void BtLinkFeatures::closePairing() noexcept { pairing_.close(); }

// uses-cert: stamp GOLD 5EF4-80DE-9737-F4A3
void BtLinkFeatures::dropPairing() noexcept { pairing_.forget(); }

// uses-cert: stamp GOLD 2D84-01C9-C3AE-5C32
void BtLinkFeatures::markPairingSent() noexcept { pairing_.markSent(); }

// uses-cert: stamp GOLD 704A-2260-4936-54A1
void BtLinkFeatures::forgetModule() noexcept { tracker_.forgetModule(); }

// uses-cert: stamp GOLD 5550-7A93-908A-DD58
std::optional<BtAtCommand> BtLinkFeatures::pendingPairing() const noexcept
{
    return pairing_.pending();
}

// uses-cert: stamp GOLD 6579-FB53-D068-63E8
bool BtLinkFeatures::isPairingOpen() const noexcept
{
    return pairing_.isOpen();
}

// uses-cert: stamp GOLD 3DC3-2293-27CC-7FB7
A2dpState BtLinkFeatures::a2dp() const noexcept { return tracker_.state(); }

// uses-cert: stamp GOLD F1D5-D870-FF03-A7A1
std::uint32_t BtLinkFeatures::pairingRefusals() const noexcept
{
    return pairingRefusals_;
}

}  // namespace bt1058
