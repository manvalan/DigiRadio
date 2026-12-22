// uses-cert: stamp-file GOLD 40C6-D386-D307-CE62
/// @file
/// The atomic cell of the safe return status.

#include "boot/safe_return_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 1845-D3E4-D6A4-B643
void SafeReturnStatusCell::set(SafeReturnStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 3EB6-102C-93DC-945F
SafeReturnStatus SafeReturnStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
