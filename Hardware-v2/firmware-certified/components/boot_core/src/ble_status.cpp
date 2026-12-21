// uses-cert: stamp-file GOLD BD91-C625-E3EF-6F96
/// @file
/// Shared status of the maintenance BLE.

#include "boot/ble_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 60D5-48D0-70C8-C722
void BleStatusCell::set(BleStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 179A-5181-A4D1-C0D9
BleStatus BleStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
