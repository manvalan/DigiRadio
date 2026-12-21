// uses-cert: stamp-file GOLD FAEA-70A5-C639-F631
/// @file
/// Signs of life of the BT1058: what was heard, and the pings.
#pragma once

#include <cstdint>

#include "bt1058/bt_power_sequencer.hpp"

namespace bt1058 {

/// Says whether the module was heard or is lost, and when the next ping is
/// due, on the time it is given (32-bit milliseconds, with wrap).
// uses-cert: stamp GOLD D715-D2C1-98C5-FEDE
class BtLinkWatch {
public:
    /// Records that the module said something that shows it is alive.
    void hear() noexcept;

    /// The sign of life was passed on: forgets it.
    void consumeHeard() noexcept;

    /// A ping was answered.
    void pingAnswered() noexcept;

    /// A ping was left without answer.
    void pingMissed() noexcept;

    /// Forgets the missed pings; the next ping is due waitMs from now.
    void schedulePing(std::uint32_t nowMs, std::uint32_t waitMs) noexcept;

    /// A ping was just written; the missed ones stay counted.
    void pingSent(std::uint32_t nowMs) noexcept;

    /// Heard, else Lost after kBtPingMissesForLost misses, else Silent.
    [[nodiscard]] ModuleSignal signal() const noexcept;

    /// Whether the wait before the next ping has passed.
    [[nodiscard]] bool isPingDue(std::uint32_t nowMs) const noexcept;

private:
    /// Whether a sign of life waits to be passed on.
    enum class Sign { None, Heard };

    Sign sign_ = Sign::None;
    std::uint32_t misses_ = 0;
    std::uint32_t anchorMs_ = 0;
    std::uint32_t waitMs_ = 0;
};

}  // namespace bt1058
