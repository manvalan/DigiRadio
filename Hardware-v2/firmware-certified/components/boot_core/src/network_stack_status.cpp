// uses-cert: stamp-file GOLD 261C-9394-8E11-7D33
/// @file
/// The atomic cell of the network stack status.

#include "boot/network_stack_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 5620-8931-3B06-E36F
void NetworkStackStatusCell::set(NetworkStackStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 9CBB-C354-2BDC-B477
NetworkStackStatus NetworkStackStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
