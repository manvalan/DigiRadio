// uses-cert: stamp-file GOLD A444-02CD-0AA4-A081
/// @file
/// Signs of life of the BT1058.

#include "bt1058/bt_link_watch.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 61D3-9CCB-1CEC-7903
void BtLinkWatch::hear() noexcept { sign_ = Sign::Heard; }

// uses-cert: stamp GOLD F8D3-12FE-623B-0AA3
void BtLinkWatch::consumeHeard() noexcept { sign_ = Sign::None; }

// uses-cert: stamp GOLD BE99-D6C0-4453-24F5
void BtLinkWatch::pingAnswered() noexcept { misses_ = 0; }

// uses-cert: stamp GOLD 4827-0D82-6240-06D5
void BtLinkWatch::pingMissed() noexcept
{
    misses_ += miss_ == Miss::Counted ? 1 : 0;
}

// uses-cert: stamp GOLD 6C6D-D498-DB2E-616A
void BtLinkWatch::schedulePing(std::uint32_t nowMs,
                               std::uint32_t waitMs) noexcept
{
    misses_ = 0;
    miss_ = Miss::Ignored;
    anchorMs_ = nowMs;
    waitMs_ = waitMs;
}

// uses-cert: stamp GOLD A433-F5C9-B9CD-FF9D
void BtLinkWatch::pingSent(std::uint32_t nowMs, BtPhase phase) noexcept
{
    miss_ = phase == BtPhase::Ready ? Miss::Counted : Miss::Ignored;
    anchorMs_ = nowMs;
    waitMs_ = kBtPingPeriodMs;
}

// uses-cert: stamp GOLD 2F2B-73AF-9CBB-7311
ModuleSignal BtLinkWatch::signal() const noexcept
{
    if (sign_ == Sign::Heard) {
        return ModuleSignal::Heard;
    }
    return misses_ >= kBtPingMissesForLost ? ModuleSignal::Lost
                                           : ModuleSignal::Silent;
}

// uses-cert: stamp GOLD 2E01-D55D-D7CB-A54E
bool BtLinkWatch::isPingDue(std::uint32_t nowMs) const noexcept
{
    // The unsigned difference stays right across the wrap of the time.
    return nowMs - anchorMs_ >= waitMs_;
}

}  // namespace bt1058
