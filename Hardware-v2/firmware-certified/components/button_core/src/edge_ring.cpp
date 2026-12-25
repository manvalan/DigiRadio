// uses-cert: stamp-file GOLD 4A54-D304-BD71-938B
/// @file
/// The reader side of the ring.
#include "button/edge_ring.hpp"

namespace button {

// uses-cert: stamp GOLD 48F8-9C2E-863C-8BDE
EdgeBatch EdgeRing::drain(std::span<Edge, kEdgeSlots> out) noexcept
{
    const std::uint32_t head = head_.load(std::memory_order_acquire);
    std::uint32_t tail = tail_.load(std::memory_order_relaxed);
    std::size_t count = 0;
    for (; tail != head; ++tail, ++count) {
        out[count] = edgeAt(tail);
    }
    tail_.store(tail, std::memory_order_release);
    return {count, takeOverflow()};
}

// uses-cert: stamp GOLD 081A-DB80-FEC3-DCE4
Overflow EdgeRing::takeOverflow() noexcept
{
    return lost_.exchange(false, std::memory_order_acq_rel) ? Overflow::Yes
                                                            : Overflow::No;
}

// uses-cert: stamp GOLD 8CCB-F94A-51BF-9A4F
Edge EdgeRing::edgeAt(std::uint32_t index) const noexcept
{
    const Slot& slot = slots_[index % kEdgeSlots];
    return {core::Instant<core::us>{core::Delay<core::us>{slot.atUs}},
            slot.level};
}

}  // namespace button
