// uses-cert: stamp-file GOLD B8EC-9FC3-F11E-FAA3
/// @file
/// The atomic cell of the network stack status.

#include "boot/network_stack_status.hpp"

namespace boot {

// uses-cert: stamp GOLD C808-8B4B-B62D-9A88
void NetworkStackStatusCell::set(NetworkStackStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 4A05-77BE-14F1-421F
NetworkStackStatus NetworkStackStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
