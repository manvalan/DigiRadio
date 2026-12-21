// uses-cert: stamp-file GOLD FF65-3738-12FC-659D
/// @file
/// Signs of life of the BT1058.

#include "bt1058/bt_link_watch.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 6660-1450-E0A9-EB60
void BtLinkWatch::hear() noexcept { sign_ = Sign::Heard; }

// uses-cert: stamp GOLD 7D16-CD33-7283-1A79
void BtLinkWatch::consumeHeard() noexcept { sign_ = Sign::None; }

// uses-cert: stamp GOLD EA08-0EC0-6786-610B
void BtLinkWatch::pingAnswered() noexcept { misses_ = 0; }

// uses-cert: stamp GOLD 51B8-F5FB-0EDE-B98C
void BtLinkWatch::pingMissed() noexcept
{
    misses_ += miss_ == Miss::Counted ? 1 : 0;
}

// uses-cert: stamp GOLD 64F8-A732-C32C-BBF9
void BtLinkWatch::schedulePing(std::uint32_t nowMs,
                               std::uint32_t waitMs) noexcept
{
    misses_ = 0;
    miss_ = Miss::Ignored;
    anchorMs_ = nowMs;
    waitMs_ = waitMs;
}

// uses-cert: stamp GOLD 82A3-EA9F-F09D-00E0
void BtLinkWatch::pingSent(std::uint32_t nowMs, BtPhase phase) noexcept
{
    miss_ = phase == BtPhase::Ready ? Miss::Counted : Miss::Ignored;
    anchorMs_ = nowMs;
    waitMs_ = kBtPingPeriodMs;
}

// uses-cert: stamp GOLD BD89-1CA7-53FC-5410
void BtLinkWatch::deferQuery(std::uint32_t nowMs) noexcept
{
    queryAnchorMs_ = nowMs;
}

// uses-cert: stamp GOLD ABFB-0C4E-9282-EA4E
void BtLinkWatch::querySent(std::uint32_t nowMs, BtPhase phase) noexcept
{
    deferQuery(nowMs);
    pingSent(nowMs, phase);
}

// uses-cert: stamp GOLD 7B55-3CC6-A757-E0D7
bool BtLinkWatch::isQueryDue(std::uint32_t nowMs) const noexcept
{
    // The unsigned difference stays right across the wrap of the time.
    return nowMs - queryAnchorMs_ >= kBtA2dpPollPeriodMs;
}

// uses-cert: stamp GOLD 62D7-FAC1-4244-677E
ModuleSignal BtLinkWatch::signal() const noexcept
{
    if (sign_ == Sign::Heard) {
        return ModuleSignal::Heard;
    }
    return misses_ >= kBtPingMissesForLost ? ModuleSignal::Lost
                                           : ModuleSignal::Silent;
}

// uses-cert: stamp GOLD AC29-F0CC-F2BB-371D
bool BtLinkWatch::isPingDue(std::uint32_t nowMs) const noexcept
{
    // The unsigned difference stays right across the wrap of the time.
    return nowMs - anchorMs_ >= waitMs_;
}

}  // namespace bt1058
