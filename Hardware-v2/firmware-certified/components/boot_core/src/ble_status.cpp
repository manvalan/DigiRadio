// uses-cert: stamp-file GOLD 39E0-FEA5-F892-1866
/// @file
/// Shared status of the maintenance BLE.

#include "boot/ble_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 2555-5B15-D116-0C6C
void BleStatusCell::set(BleStatus status) noexcept
{
    status_.store(status, std::memory_order_release);
}

// uses-cert: stamp GOLD A37F-0E0D-381B-7530
BleStatus BleStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_acquire);
}

// uses-cert: stamp GOLD A1FE-49DE-4703-9EF7
void BleStatusCell::countStackFailure() noexcept
{
    failures_.fetch_add(1, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 7B66-61B9-5F6A-6504
void BleStatusCell::clearStackFailures() noexcept
{
    failures_.store(0, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 733C-3318-07D9-FB98
BleFailureCount BleStatusCell::stackFailuresInARow() const noexcept
{
    return failures_.load(std::memory_order_relaxed);
}

}  // namespace boot
