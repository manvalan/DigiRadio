// uses-cert: stamp-file GOLD E144-4CC0-F663-5186
/// @file
/// The status, copied whole under one lock.

#include "boot/install_status.hpp"

namespace boot {

// uses-cert: stamp GOLD D07B-F207-859C-5CFD
void InstallStatusCell::set(const InstallStatus& status)
{
    const std::lock_guard held{mutex_};
    status_ = status;
}

// uses-cert: stamp GOLD 4F43-1060-776D-717D
InstallStatus InstallStatusCell::get() const
{
    const std::lock_guard held{mutex_};
    return status_;
}

}  // namespace boot
