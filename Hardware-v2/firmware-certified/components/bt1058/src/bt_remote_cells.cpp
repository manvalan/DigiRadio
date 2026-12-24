// uses-cert: stamp-file GOLD AAFA-94D6-B148-137C
/// @file
/// Cells shared between the commands and the task of the BT1058.

#include "bt1058/bt_remote_cells.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 6445-8613-75EC-E4C9
void BtPairRequestCell::requestOpen() noexcept
{
    openAsked_.store(true, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD FB72-D0D0-E22D-3798
void BtPairRequestCell::passTo(BtModuleSession& session,
                               core::Instant<core::ms> now) noexcept
{
    if (openAsked_.exchange(false, std::memory_order_relaxed)) {
        session.openPairing(now);
    }
}

// uses-cert: stamp GOLD 5E20-02F6-6549-9D5A
void BtLinkStateCell::set(A2dpState a2dp, BtPairingState pairing) noexcept
{
    a2dp_.store(a2dp, std::memory_order_relaxed);
    pairing_.store(pairing, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD DE95-5906-FE62-3343
A2dpState BtLinkStateCell::a2dp() const noexcept
{
    return a2dp_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 2F81-8C8C-6709-B7D2
BtPairingState BtLinkStateCell::pairing() const noexcept
{
    return pairing_.load(std::memory_order_relaxed);
}

}  // namespace bt1058
