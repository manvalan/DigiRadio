// uses-cert: stamp-file GOLD D1D3-6F7E-A57F-03D1
/// @file
/// The atomic cell of the safe return status.

#include "boot/safe_return_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 57FC-931F-766D-5999
void SafeReturnStatusCell::set(SafeReturnStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 5F1F-EA0F-FFDB-40BC
SafeReturnStatus SafeReturnStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
