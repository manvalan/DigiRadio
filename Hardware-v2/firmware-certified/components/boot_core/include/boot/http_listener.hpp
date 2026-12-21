// uses-cert: stamp-file GOLD C708-3066-DD41-F7B7
/// @file
/// Interface of the HTTP server that serves the boot endpoints.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// Starts the HTTP server on the boot port.
// uses-cert: stamp GOLD 8E8F-7726-13F3-7D70
class IHttpListener {
public:
    /// Lets the concrete server release its resources.
    virtual ~IHttpListener() = default;

    /// Starts listening; fails when the server cannot bind its port.
    [[nodiscard]] virtual std::expected<void, BootError> start() = 0;
};

}  // namespace boot
