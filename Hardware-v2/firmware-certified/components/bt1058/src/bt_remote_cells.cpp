// uses-cert: stamp-file GOLD 7CCC-F37A-1DFA-A6B1
/// @file
/// Cells shared between the commands and the task of the BT1058.

#include "bt1058/bt_remote_cells.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 0772-03C7-8301-3CAB
void BtPairRequestCell::requestOpen() noexcept
{
    openAsked_.store(true, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 2407-621C-335B-3812
void BtPairRequestCell::passTo(BtModuleSession& session,
                               std::uint32_t nowMs) noexcept
{
    if (openAsked_.exchange(false, std::memory_order_relaxed)) {
        session.openPairing(nowMs);
    }
}

// uses-cert: stamp GOLD 7487-F9D4-BF77-86C2
void BtLinkStateCell::set(A2dpState a2dp, BtPairing pairing) noexcept
{
    a2dp_.store(a2dp, std::memory_order_relaxed);
    pairing_.store(pairing, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD CAA3-E5BB-D21F-7099
A2dpState BtLinkStateCell::a2dp() const noexcept
{
    return a2dp_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD A653-B288-0B7D-8EAF
BtPairing BtLinkStateCell::pairing() const noexcept
{
    return pairing_.load(std::memory_order_relaxed);
}

}  // namespace bt1058
