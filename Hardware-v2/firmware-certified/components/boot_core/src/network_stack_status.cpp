// uses-cert: stamp-file GOLD 783C-70C7-2164-A3F2
/// @file
/// The atomic cell of the network stack status.

#include "boot/network_stack_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 026E-2FD0-C0CE-C86A
void NetworkStackStatusCell::set(NetworkStackStatus status,
                                 StackAttempts attempts) noexcept
{
    attempts_.store(attempts, std::memory_order_relaxed);
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 7779-0EE0-49C9-E10C
NetworkStackStatus NetworkStackStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD CF40-3C7D-CBB3-2977
StackAttempts NetworkStackStatusCell::attempts() const noexcept
{
    return attempts_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 68FA-C3D7-E23A-5F1D
void NetworkStackStatusCell::setAppServer(AppServerStatus status) noexcept
{
    appServer_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD DC09-417C-01A5-0970
AppServerStatus NetworkStackStatusCell::appServer() const noexcept
{
    return appServer_.load(std::memory_order_relaxed);
}

}  // namespace boot
