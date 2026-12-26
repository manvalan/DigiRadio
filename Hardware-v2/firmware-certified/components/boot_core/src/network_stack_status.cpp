// uses-cert: stamp-file GOLD 215B-397D-6369-7E5E
/// @file
/// The atomic cell of the network stack status.

#include "boot/network_stack_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 6467-45FC-0DC8-AB9F
void NetworkStackStatusCell::set(NetworkStackStatus status,
                                 StackAttempts attempts) noexcept
{
    attempts_.store(attempts, std::memory_order_relaxed);
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 032B-3E13-B59A-02C7
NetworkStackStatus NetworkStackStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

// uses-cert: stamp GOLD CF02-86EA-7E37-6E4B
StackAttempts NetworkStackStatusCell::attempts() const noexcept
{
    return attempts_.load(std::memory_order_relaxed);
}

}  // namespace boot
