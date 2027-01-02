// uses-cert: stamp-file GOLD 465A-D44F-26B9-A0F7
/// @file
/// The latest losses of the address, in a ring.

#include "ble_maint/drop_history.hpp"

#include <algorithm>

namespace ble_maint {

// uses-cert: stamp GOLD 3AE3-CD12-269F-5F98
void DropHistory::note(core::Instant<core::ms> at) noexcept
{
    drops_[next_] = at;
    next_ = (next_ + 1) % drops_.size();
}

// uses-cert: stamp GOLD AA52-BF70-711C-2D3F
std::size_t DropHistory::countWithin(core::Delay<core::ms> window,
                                     core::Instant<core::ms> now) const noexcept
{
    return static_cast<std::size_t>(std::ranges::count_if(
        drops_, [&](const std::optional<core::Instant<core::ms>>& drop) {
            return drop && now - *drop < window;
        }));
}

}  // namespace ble_maint
