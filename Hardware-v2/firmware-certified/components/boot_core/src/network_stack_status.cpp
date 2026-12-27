// uses-cert: stamp-file GOLD 153A-76DE-2DCB-CACC
/// @file
/// The atomic cell of the network stack status.

#include "boot/network_stack_status.hpp"

namespace boot {

// uses-cert: stamp GOLD B6FC-9FD1-B768-E0BD
void NetworkStackStatusCell::set(NetworkStackStatus status,
                                 StackAttempts attempts) noexcept
{
    attempts_.store(attempts, std::memory_order_relaxed);
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 15F2-FEE1-224F-6D4D
NetworkStackStatus NetworkStackStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD FAAF-7886-73FE-7016
StackAttempts NetworkStackStatusCell::attempts() const noexcept
{
    return attempts_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD AFE6-834F-11E1-71E5
void NetworkStackStatusCell::setAppServer(AppServerStatus status) noexcept
{
    appServer_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 9F1D-3210-559F-F345
AppServerStatus NetworkStackStatusCell::appServer() const noexcept
{
    return appServer_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 4555-A096-E197-CE56
void NetworkStackStatusCell::setEventLoop(EventLoopStatus status) noexcept
{
    eventLoop_.store(status, std::memory_order_release);
}

// uses-cert: stamp GOLD 050A-626D-2088-F120
EventLoopStatus NetworkStackStatusCell::eventLoop() const noexcept
{
    return eventLoop_.load(std::memory_order_acquire);
}

}  // namespace boot
