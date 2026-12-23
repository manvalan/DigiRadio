// uses-cert: stamp-file GOLD 980E-D875-2AC2-77E5
/// @file
/// Signs of life of the BT1058.

#include "bt1058/bt_link_watch.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD C622-5C2F-641F-8825
void BtLinkWatch::hear() noexcept { sign_ = Sign::Heard; }

// uses-cert: stamp GOLD 19E1-DAFC-5454-882B
void BtLinkWatch::consumeHeard() noexcept { sign_ = Sign::None; }

// uses-cert: stamp GOLD 818D-3017-8F8E-391F
void BtLinkWatch::pingAnswered() noexcept { misses_ = 0; }

// uses-cert: stamp GOLD 6236-66FA-B925-979B
void BtLinkWatch::pingMissed() noexcept
{
    misses_ += miss_ == Miss::Counted ? 1 : 0;
}

// uses-cert: stamp GOLD 7CDF-D3B6-CAF3-81BB
void BtLinkWatch::schedulePing(core::Instant<core::ms> now,
                               std::uint32_t waitMs) noexcept
{
    misses_ = 0;
    miss_ = Miss::Ignored;
    anchor_ = now;
    waitMs_ = waitMs;
}

// uses-cert: stamp GOLD 5DB0-7CAA-FFCB-9BE7
void BtLinkWatch::pingSent(core::Instant<core::ms> now, BtPhase phase) noexcept
{
    miss_ = phase == BtPhase::Ready ? Miss::Counted : Miss::Ignored;
    anchor_ = now;
    waitMs_ = kBtPingPeriodMs;
}

// uses-cert: stamp GOLD C657-9648-715F-14B0
void BtLinkWatch::deferQuery(core::Instant<core::ms> now) noexcept
{
    queryAnchor_ = now;
}

// uses-cert: stamp GOLD C9AF-5730-39E8-534E
void BtLinkWatch::querySent(core::Instant<core::ms> now, BtPhase phase) noexcept
{
    deferQuery(now);
    pingSent(now, phase);
}

// uses-cert: stamp GOLD 1C7B-8380-7FEA-050D
bool BtLinkWatch::isQueryDue(core::Instant<core::ms> now) const noexcept
{
    return now - queryAnchor_ >= core::Delay<core::ms>{kBtA2dpPollPeriodMs};
}

// uses-cert: stamp GOLD C2B8-2481-E0E4-2E21
bool BtLinkWatch::isHeldBack(core::Instant<core::ms> now) const noexcept
{
    const auto period = core::Delay<core::ms>{kBtStreamingProbePeriodMs};
    return misses_ == 0 && now - anchor_ < period;
}

// uses-cert: stamp GOLD A6D4-D70B-2977-7EC5
ModuleSignal BtLinkWatch::signal() const noexcept
{
    if (sign_ == Sign::Heard) {
        return ModuleSignal::Heard;
    }
    return misses_ >= kBtPingMissesForLost ? ModuleSignal::Lost
                                           : ModuleSignal::Silent;
}

// uses-cert: stamp GOLD 7208-EE8A-1129-8C3A
bool BtLinkWatch::isPingDue(core::Instant<core::ms> now) const noexcept
{
    return now - anchor_ >= core::Delay<core::ms>{waitMs_};
}

}  // namespace bt1058
