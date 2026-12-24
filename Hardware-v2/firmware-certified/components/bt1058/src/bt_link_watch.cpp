// uses-cert: stamp-file GOLD EEE9-E539-B90C-CB7D
/// @file
/// Signs of life of the BT1058.

#include "bt1058/bt_link_watch.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD AF0B-28C9-11D1-4925
void BtLinkWatch::hear() noexcept { sign_ = Sign::Heard; }

// uses-cert: stamp GOLD 80CB-1F60-4D65-B143
void BtLinkWatch::consumeHeard() noexcept { sign_ = Sign::None; }

// uses-cert: stamp GOLD 8324-6689-AC4F-0ABA
void BtLinkWatch::pingAnswered() noexcept { misses_ = 0; }

// uses-cert: stamp GOLD FCBA-EBFA-1D08-432C
void BtLinkWatch::pingMissed() noexcept
{
    misses_ += miss_ == Miss::Counted ? 1 : 0;
}

// uses-cert: stamp GOLD EE13-9C87-F9EF-0D72
void BtLinkWatch::schedulePing(core::Instant<core::ms> now,
                               std::uint32_t waitMs) noexcept
{
    misses_ = 0;
    miss_ = Miss::Ignored;
    anchor_ = now;
    waitMs_ = waitMs;
}

// uses-cert: stamp GOLD 9D63-F5B7-8552-6C94
void BtLinkWatch::pingSent(core::Instant<core::ms> now, BtPhase phase) noexcept
{
    miss_ = phase == BtPhase::Ready ? Miss::Counted : Miss::Ignored;
    anchor_ = now;
    waitMs_ = kBtPingPeriodMs;
}

// uses-cert: stamp GOLD 8D37-E47B-1E16-9BEE
void BtLinkWatch::deferQuery(core::Instant<core::ms> now) noexcept
{
    queryAnchor_ = now;
}

// uses-cert: stamp GOLD 90F0-C29B-3CE9-579F
void BtLinkWatch::querySent(core::Instant<core::ms> now, BtPhase phase) noexcept
{
    deferQuery(now);
    pingSent(now, phase);
}

// uses-cert: stamp GOLD 3250-B5C6-CA4B-0E1D
bool BtLinkWatch::isQueryDue(core::Instant<core::ms> now) const noexcept
{
    return now - queryAnchor_ >= core::Delay<core::ms>{kBtA2dpPollPeriodMs};
}

// uses-cert: stamp GOLD 544F-93B6-1CBA-FE72
bool BtLinkWatch::isHeldBack(core::Instant<core::ms> now) const noexcept
{
    const auto period = core::Delay<core::ms>{kBtStreamingProbePeriodMs};
    return misses_ == 0 && now - anchor_ < period;
}

// uses-cert: stamp GOLD 3042-FEA5-6C8B-13E0
ModuleSignal BtLinkWatch::signal() const noexcept
{
    if (sign_ == Sign::Heard) {
        return ModuleSignal::Heard;
    }
    return misses_ >= kBtPingMissesForLost ? ModuleSignal::Lost
                                           : ModuleSignal::Silent;
}

// uses-cert: stamp GOLD E955-17EB-1979-4025
bool BtLinkWatch::isPingDue(core::Instant<core::ms> now) const noexcept
{
    return now - anchor_ >= core::Delay<core::ms>{waitMs_};
}

}  // namespace bt1058
