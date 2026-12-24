// uses-cert: stamp-file GOLD A8E1-EEFF-6060-E573
/// @file
/// Growing pauses of the tries on the BT1058.

#include "bt1058/bt_backoff.hpp"

#include <algorithm>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 4A76-72C1-6766-F16F
void BtBackoff::grow() noexcept
{
    failures_ = std::min(failures_ + 1, kBtRetryPausesMs.size());
}

// uses-cert: stamp GOLD 864B-E40D-DB6B-46F6
void BtBackoff::reset() noexcept { failures_ = 0; }

// uses-cert: stamp GOLD D476-9826-7C02-EAF6
core::Delay<core::ms> BtBackoff::pause() const noexcept
{
    const std::size_t index = hasFailed() ? failures_ - 1 : 0;
    return core::Delay<core::ms>{kBtRetryPausesMs[index]};
}

// uses-cert: stamp GOLD B802-C553-A3CE-5C53
bool BtBackoff::hasFailed() const noexcept { return failures_ != 0; }

}  // namespace bt1058
