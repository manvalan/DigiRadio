// uses-cert: stamp-file GOLD 7925-AD6C-F232-98CD
/// @file
/// Signs of life of the BT1058.

#include "bt1058/bt_link_watch.hpp"

#include <cstdint>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD F958-85C0-BC50-846F
void BtLinkWatch::hear() noexcept { sign_ = Sign::Heard; }

// uses-cert: stamp GOLD 1E40-2196-1258-838F
void BtLinkWatch::consumeHeard() noexcept { sign_ = Sign::None; }

// uses-cert: stamp GOLD 1C82-6E0C-6870-13C5
void BtLinkWatch::pingAnswered() noexcept { misses_ = 0; }

// uses-cert: stamp GOLD EE35-8367-7F84-AB36
void BtLinkWatch::pingMissed() noexcept { ++misses_; }

// uses-cert: stamp GOLD E5D1-3F30-F249-2A3F
void BtLinkWatch::schedulePing(std::uint32_t nowMs,
                               std::uint32_t waitMs) noexcept
{
    misses_ = 0;
    anchorMs_ = nowMs;
    waitMs_ = waitMs;
}

// uses-cert: stamp GOLD 8962-D758-AE11-4569
void BtLinkWatch::pingSent(std::uint32_t nowMs) noexcept
{
    anchorMs_ = nowMs;
    waitMs_ = kBtPingPeriodMs;
}

// uses-cert: stamp GOLD B1B6-6313-B011-9CAF
ModuleSignal BtLinkWatch::signal() const noexcept
{
    if (sign_ == Sign::Heard) {
        return ModuleSignal::Heard;
    }
    return misses_ >= kBtPingMissesForLost ? ModuleSignal::Lost
                                           : ModuleSignal::Silent;
}

// uses-cert: stamp GOLD 5FAF-F960-3BC8-B9D7
bool BtLinkWatch::isPingDue(std::uint32_t nowMs) const noexcept
{
    // The unsigned difference stays right across the wrap of the time.
    return nowMs - anchorMs_ >= waitMs_;
}

}  // namespace bt1058
