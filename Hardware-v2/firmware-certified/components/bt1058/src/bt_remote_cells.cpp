// uses-cert: stamp-file GOLD 62C1-4807-241F-6350
/// @file
/// Cells shared between the commands and the task of the BT1058.

#include "bt1058/bt_remote_cells.hpp"

#include <utility>

#include "bt1058/bt_constants.hpp"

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

// uses-cert: stamp GOLD 301D-AF42-757B-9AE2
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

// uses-cert: stamp GOLD 94A9-33A0-B0E5-FA1D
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
