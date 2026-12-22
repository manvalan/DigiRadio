// uses-cert: stamp-file GOLD 00F8-3E44-F5AB-9C54
/// @file
/// Signs of life of the BT1058: what was heard, and the pings.
#pragma once

#include <cstdint>

#include "bt1058/bt_power_sequencer.hpp"

namespace bt1058 {

/// Says whether the module was heard or is lost, and when the next ping is
/// due, on the time it is given (32-bit milliseconds, with wrap).
// uses-cert: stamp GOLD CE91-CCB0-F9BB-2B47
class BtLinkWatch {
public:
    /// Records that the module said something that shows it is alive.
    void hear() noexcept;

    /// The sign of life was passed on: forgets it.
    void consumeHeard() noexcept;

    /// A ping was answered.
    void pingAnswered() noexcept;

    /// A ping was left without answer. It counts only when it was written
    /// with the module ready.
    void pingMissed() noexcept;

    /// Forgets the missed pings; the next ping is due waitMs from now.
    void schedulePing(std::uint32_t nowMs, std::uint32_t waitMs) noexcept;

    /// A ping was just written in the phase; the missed ones stay counted.
    void pingSent(std::uint32_t nowMs, BtPhase phase) noexcept;

    /// Heard, else Lost after kBtPingMissesForLost misses, else Silent.
    [[nodiscard]] ModuleSignal signal() const noexcept;

    /// Whether the wait before the next ping has passed.
    [[nodiscard]] bool isPingDue(std::uint32_t nowMs) const noexcept;

private:
    /// Whether a sign of life waits to be passed on.
    enum class Sign { None, Heard };

    /// Whether the last ping counts when it is left without answer.
    enum class Miss { Ignored, Counted };

    Sign sign_ = Sign::None;
    Miss miss_ = Miss::Ignored;
    std::uint32_t misses_ = 0;
    std::uint32_t anchorMs_ = 0;
    std::uint32_t waitMs_ = 0;
};

}  // namespace bt1058
