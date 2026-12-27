// uses-cert: stamp-file GOLD 1366-FE20-3D38-49D8
/// @file
/// Interface of the network stack the server and the station stand on.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// The TCP/IP stack and the system event loop. It does not depend on any
/// credentials: the server needs it even when there is no network to join.
// uses-cert: stamp GOLD 16A1-0918-27DA-5D53
class INetworkStack {
public:
    /// Lets the concrete stack release its resources.
    virtual ~INetworkStack() = default;

    /// Starts the stack. Starting a started stack is a success.
    [[nodiscard]] virtual std::expected<void, BootError> start() = 0;

    /// Whether the default event loop exists. It does not depend on the
    /// netif, and the BLE needs only this.
    [[nodiscard]] virtual bool eventLoopReady() const noexcept = 0;
};

}  // namespace boot
