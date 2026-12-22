// uses-cert: stamp-file GOLD 54BC-A29E-ED9F-C37D
/// @file
/// Signs of life of the BT1058.

#include "bt1058/bt_link_watch.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD B580-E378-C750-7B64
void BtLinkWatch::hear() noexcept { sign_ = Sign::Heard; }

// uses-cert: stamp GOLD CB26-633D-6BC7-6AD0
void BtLinkWatch::consumeHeard() noexcept { sign_ = Sign::None; }

// uses-cert: stamp GOLD 6B36-C7CE-6782-552F
void BtLinkWatch::pingAnswered() noexcept { misses_ = 0; }

// uses-cert: stamp GOLD 76BD-0E95-6D20-BBBB
void BtLinkWatch::pingMissed() noexcept
{
    misses_ += miss_ == Miss::Counted ? 1 : 0;
}

// uses-cert: stamp GOLD CC4B-4819-2A87-CE44
void BtLinkWatch::schedulePing(core::Instant<core::ms> now,
                               std::uint32_t waitMs) noexcept
{
    misses_ = 0;
    miss_ = Miss::Ignored;
    anchor_ = now;
    waitMs_ = waitMs;
}

// uses-cert: stamp GOLD 7D4E-CEB4-1671-1DE6
void BtLinkWatch::pingSent(core::Instant<core::ms> now, BtPhase phase) noexcept
{
    miss_ = phase == BtPhase::Ready ? Miss::Counted : Miss::Ignored;
    anchor_ = now;
    waitMs_ = kBtPingPeriodMs;
}

// uses-cert: stamp GOLD 9294-1035-DEA9-9E10
void BtLinkWatch::deferQuery(core::Instant<core::ms> now) noexcept
{
    queryAnchor_ = now;
}

// uses-cert: stamp GOLD E5D3-899C-D4FA-F850
void BtLinkWatch::querySent(core::Instant<core::ms> now, BtPhase phase) noexcept
{
    deferQuery(now);
    pingSent(now, phase);
}

// uses-cert: stamp GOLD 5621-BFBC-1E86-B145
bool BtLinkWatch::isQueryDue(core::Instant<core::ms> now) const noexcept
{
    return now - queryAnchor_ >= core::Delay<core::ms>{kBtA2dpPollPeriodMs};
}

// uses-cert: stamp GOLD 6B81-88AA-7822-AA72
ModuleSignal BtLinkWatch::signal() const noexcept
{
    if (sign_ == Sign::Heard) {
        return ModuleSignal::Heard;
    }
    return misses_ >= kBtPingMissesForLost ? ModuleSignal::Lost
                                           : ModuleSignal::Silent;
}

// uses-cert: stamp GOLD FE4D-D518-6D44-EC31
bool BtLinkWatch::isPingDue(core::Instant<core::ms> now) const noexcept
{
    return now - anchor_ >= core::Delay<core::ms>{waitMs_};
}

}  // namespace bt1058
