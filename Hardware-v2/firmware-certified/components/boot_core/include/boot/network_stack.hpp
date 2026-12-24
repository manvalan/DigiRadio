// uses-cert: stamp-file GOLD E73E-F0BB-2145-E315
/// @file
/// Interface of the network stack the server and the station stand on.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// The TCP/IP stack and the system event loop. It does not depend on any
/// credentials: the server needs it even when there is no network to join.
// uses-cert: stamp GOLD F100-B465-F0AE-CCB3
class INetworkStack {
public:
    /// Lets the concrete stack release its resources.
    virtual ~INetworkStack() = default;

    /// Starts the stack. Starting a started stack is a success.
    [[nodiscard]] virtual std::expected<void, BootError> start() = 0;
};

}  // namespace boot
