// uses-cert: stamp-file GOLD C95F-0A32-F427-8A06
/// @file
/// Shared status of the Bluetooth module.

#include "boot/bt_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 7824-9691-D6A9-5803
void BtStatusCell::set(BtStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 49E1-57D4-0557-9EE9
BtStatus BtStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
