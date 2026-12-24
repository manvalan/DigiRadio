// uses-cert: stamp-file GOLD E055-C30D-38D3-21CE
/// @file
/// Cells shared between the commands and the task of the BT1058.

#include "bt1058/bt_remote_cells.hpp"

#include <utility>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 8DD7-5345-D99C-C341
void BtPairRequestCell::requestOpen() noexcept
{
    openAsked_.store(true, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD DCB1-BDC8-BFE2-FAB4
void BtPairRequestCell::passTo(BtModuleSession& session,
                               core::Instant<core::ms> now) noexcept
{
    if (openAsked_.exchange(false, std::memory_order_relaxed)) {
        session.openPairing(now);
    }
}

// uses-cert: stamp GOLD 0F88-9C91-E770-9E64
void BtLinkStateCell::set(A2dpState a2dp, BtPairingState pairing) noexcept
{
    a2dp_.store(a2dp, std::memory_order_relaxed);
    pairing_.store(pairing, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 2AF2-1743-801A-A715
A2dpState BtLinkStateCell::a2dp() const noexcept
{
    return a2dp_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD AB3E-303A-DEFD-89D7
BtPairingState BtLinkStateCell::pairing() const noexcept
{
    return pairing_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD BBE2-D4DB-4007-3CF1
void BtListeningCell::publish(SpeakerListening state,
                              core::Instant<core::ms> now) noexcept
{
    if (state == reading().state) {
        return;
    }
    const auto since = static_cast<std::uint64_t>(now.fromOrigin().value());
    word_.store((since << kBtListeningStateBits) | std::to_underlying(state),
                std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 1002-B2CF-430D-14EE
SpeakerReading BtListeningCell::reading() const noexcept
{
    constexpr std::uint64_t kStateMask =
        (std::uint64_t{1} << kBtListeningStateBits) - 1;
    const std::uint64_t word = word_.load(std::memory_order_relaxed);
    const core::Delay<core::ms> since{
        static_cast<std::int64_t>(word >> kBtListeningStateBits)};
    return {static_cast<SpeakerListening>(word & kStateMask),
            core::Instant<core::ms>{since}};
}

}  // namespace bt1058
