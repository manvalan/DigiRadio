// uses-cert: stamp-file GOLD F4CC-FA9F-79AB-86B8
/// @file
/// Interface of the network stack the server and the station stand on.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// The TCP/IP stack and the system event loop. It does not depend on any
/// credentials: the server needs it even when there is no network to join.
// uses-cert: stamp GOLD 70B7-3030-1CF5-4C71
class INetworkStack {
public:
    /// Lets the concrete stack release its resources.
    virtual ~INetworkStack() = default;

    /// Starts the stack. Starting a started stack is a success.
    [[nodiscard]] virtual std::expected<void, BootError> start() = 0;
};

}  // namespace boot
