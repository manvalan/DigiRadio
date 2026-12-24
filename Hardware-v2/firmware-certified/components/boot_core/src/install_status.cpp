// uses-cert: stamp-file GOLD A26A-C325-4599-8F76
/// @file
/// The status, copied whole under one lock.

#include "boot/install_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 3AEA-93DA-F4A1-2FDA
void InstallStatusCell::set(const InstallStatus& status)
{
    const std::lock_guard held{mutex_};
    status_ = status;
}

// uses-cert: stamp GOLD 341D-007C-8B9B-91EC
InstallStatus InstallStatusCell::get() const
{
    const std::lock_guard held{mutex_};
    return status_;
}

}  // namespace boot
