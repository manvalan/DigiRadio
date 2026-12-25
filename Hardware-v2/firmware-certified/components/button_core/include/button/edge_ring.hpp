// uses-cert: stamp-file GOLD 9632-7C64-A036-13B1
/// @file
/// The ring between the interrupt of the button and the loop that reads it:
/// one writer, one reader, no lock.
#pragma once

#include <atomic>
#include <cstdint>
#include <span>

#include "button/button_constants.hpp"
#include "button/button_types.hpp"

namespace button {

/// A fixed ring of kEdgeSlots edges. A slot belongs to the writer until the
/// head passes it and to the reader until the tail passes it. When the ring
/// is full the new edge is dropped and the reader is told.
// uses-cert: stamp GOLD 263F-BC02-0EE9-989F
class EdgeRing {
public:
    /// Writes one edge. Only the one writer calls it. It is always inlined,
    /// so that an interrupt placed in IRAM calls nothing in flash.
    // uses-cert: stamp GOLD 300F-7AAF-B70F-A7A9
    [[gnu::always_inline]] inline void push(std::int64_t atUs,
                                            boot::ButtonLevel level) noexcept
    {
        const std::uint32_t head = head_.load(std::memory_order_relaxed);
        if (isFull(head)) {
            lost_.store(true, std::memory_order_release);
            return;
        }
        Slot& slot = slots_[head % kEdgeSlots];
        slot.atUs = atUs;
        slot.level = level;
        head_.store(head + 1, std::memory_order_release);
    }

    /// Takes every edge written so far, oldest first, and whether one was
    /// dropped since the last call. Only the one reader calls it.
    [[nodiscard]] EdgeBatch drain(
        std::span<Edge, kEdgeSlots> out) noexcept;

private:
    /// One edge as the writer stores it.
    // uses-cert: stamp GOLD C0BF-808C-6EB1-4C59
    struct Slot {
        /// Microseconds since the boot.
        std::int64_t atUs;
        /// The level after the edge.
        boot::ButtonLevel level;
    };

    /// Whether an edge was dropped since the last call; clears the mark.
    [[nodiscard]] Overflow takeOverflow() noexcept;

    /// The edge stored at that index of the free-running count.
    [[nodiscard]] Edge edgeAt(std::uint32_t index) const noexcept;

    /// Whether the reader still owns the slot the head points at.
    // uses-cert: stamp GOLD A3A0-A872-99D9-10F5
    [[nodiscard, gnu::always_inline]] inline bool isFull(
        std::uint32_t head) const noexcept
    {
        return head - tail_.load(std::memory_order_acquire) >= kEdgeSlots;
    }

    Slot slots_[kEdgeSlots]{};
    /// Edges written since the start; only the writer stores it.
    std::atomic<std::uint32_t> head_{0};
    /// Edges taken since the start; only the reader stores it.
    std::atomic<std::uint32_t> tail_{0};
    std::atomic<bool> lost_{false};
};

}  // namespace button
