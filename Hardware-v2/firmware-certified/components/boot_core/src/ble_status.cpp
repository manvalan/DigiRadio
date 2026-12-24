// uses-cert: stamp-file GOLD 0451-87FF-47EE-A14F
/// @file
/// Shared status of the maintenance BLE.

#include "boot/ble_status.hpp"

namespace boot {

// uses-cert: stamp GOLD C37F-5F19-4289-3928
void BleStatusCell::set(BleStatus status) noexcept
{
    status_.store(status, std::memory_order_release);
}

// uses-cert: stamp GOLD 9204-3FF0-72B9-FD47
BleStatus BleStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_acquire);
}

// uses-cert: stamp GOLD 68AB-596F-91BE-DE07
void BleStatusCell::countStackFailure() noexcept
{
    failures_.fetch_add(1, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 3EC0-5386-D313-98BC
void BleStatusCell::clearStackFailures() noexcept
{
    failures_.store(0, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 6314-52CA-5DC3-77FD
BleFailureCount BleStatusCell::stackFailuresInARow() const noexcept
{
    return failures_.load(std::memory_order_relaxed);
}

}  // namespace boot
