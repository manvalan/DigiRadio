// uses-cert: stamp-file GOLD 9088-C93B-CDC4-5803
/// @file
/// Growing pauses of the tries on the BT1058.

#include "bt1058/bt_backoff.hpp"

#include <algorithm>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD A631-D873-F383-B8AD
void BtBackoff::grow() noexcept
{
    failures_ = std::min(failures_ + 1, kBtRetryPausesMs.size());
}

// uses-cert: stamp GOLD EBF7-6C3F-95B4-7933
void BtBackoff::reset() noexcept { failures_ = 0; }

// uses-cert: stamp GOLD F341-AF4B-417D-B152
core::Delay<core::ms> BtBackoff::pause() const noexcept
{
    const std::size_t index = hasFailed() ? failures_ - 1 : 0;
    return core::Delay<core::ms>{kBtRetryPausesMs[index]};
}

// uses-cert: stamp GOLD A163-32B2-BD08-62F8
bool BtBackoff::hasFailed() const noexcept { return failures_ != 0; }

}  // namespace bt1058
