// uses-cert: stamp-file GOLD 1C76-3437-2E10-9A5A
/// @file
/// The published window, under its mutex.

#include "ble_maint/ble_window_cell.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD DE97-789B-A830-9FA4
void BleWindowCell::publish(const WindowReport& report)
{
    const std::scoped_lock lock(mutex_);
    report_ = report;
}

// uses-cert: stamp GOLD 00BC-A266-DDA3-193E
WindowReport BleWindowCell::shown() const
{
    const std::scoped_lock lock(mutex_);
    return report_;
}

}  // namespace ble_maint
