// uses-cert: stamp-file GOLD 406F-E20E-68A0-3381
/// @file
/// Signs of life of the BT1058: what was heard, and the pings.
#pragma once

#include <cstdint>

#include "bt1058/bt_power_sequencer.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// Says whether the module was heard or is lost, and when the next ping is
/// due, on the instant it is given.
// uses-cert: stamp GOLD CC77-07B6-65A0-6A6C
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
    void schedulePing(core::Instant<core::ms> now,
                      std::uint32_t waitMs) noexcept;

    /// A ping was just written in the phase; the missed ones stay counted.
    void pingSent(core::Instant<core::ms> now, BtPhase phase) noexcept;

    /// The next query of the A2DP state is due a period from now.
    void deferQuery(core::Instant<core::ms> now) noexcept;

    /// A query of the A2DP state was just written in the phase. It stands
    /// for a ping, so its missing answer counts the same.
    void querySent(core::Instant<core::ms> now, BtPhase phase) noexcept;

    /// Whether the wait before the next query has passed.
    [[nodiscard]] bool isQueryDue(core::Instant<core::ms> now) const noexcept;

    /// Whether a probe of a streaming link must still wait: less than the
    /// streaming period since the last one, and no miss left to confirm.
    [[nodiscard]] bool isHeldBack(core::Instant<core::ms> now) const noexcept;

    /// Heard, else Lost after kBtPingMissesForLost misses, else Silent.
    [[nodiscard]] ModuleSignal signal() const noexcept;

    /// Whether the wait before the next ping has passed.
    [[nodiscard]] bool isPingDue(core::Instant<core::ms> now) const noexcept;

private:
    /// Whether a sign of life waits to be passed on.
    enum class Sign { None, Heard };

    /// Whether the last ping counts when it is left without answer.
    enum class Miss { Ignored, Counted };

    Sign sign_ = Sign::None;
    Miss miss_ = Miss::Ignored;
    std::uint32_t misses_ = 0;
    core::Instant<core::ms> anchor_{core::Delay<core::ms>{0}};
    std::uint32_t waitMs_ = 0;
    core::Instant<core::ms> queryAnchor_{core::Delay<core::ms>{0}};
};

}  // namespace bt1058
