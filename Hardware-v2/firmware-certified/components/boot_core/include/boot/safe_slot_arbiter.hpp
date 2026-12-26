// uses-cert: stamp-file GOLD 9B21-3C66-F384-D50D
/// @file
/// Who has the safe slot: the one that boots it or the one that erases it.
#pragma once

#include <atomic>
#include <cstdint>

namespace boot {

/// What the safe slot is taken for.
enum class SafeSlotUse : std::uint8_t { Free, Boot, Rewrite };

/// Taken for one use at a time, from any task: the slot chosen for the next
/// boot is never erased, and a slot being erased is never chosen.
// uses-cert: stamp GOLD D91C-537F-CFBC-922C
class SafeSlotArbiter {
public:
    /// True when the slot was free and is now taken for this use.
    [[nodiscard]] bool claim(SafeSlotUse use) noexcept;

    /// Frees the slot if it is taken for this use.
    void release(SafeSlotUse use) noexcept;

private:
    std::atomic<SafeSlotUse> use_{SafeSlotUse::Free};
};

}  // namespace boot
