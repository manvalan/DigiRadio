// uses-cert: stamp-file GOLD AA8F-4D3D-F130-A2F1
/// @file
/// Interface of the HTTP server that serves the boot endpoints.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// Starts the HTTP server on the boot port.
// uses-cert: stamp GOLD 792A-5DAC-C840-014B
class IHttpListener {
public:
    /// Lets the concrete server release its resources.
    virtual ~IHttpListener() = default;

    /// Starts listening; fails when the server cannot bind its port.
    [[nodiscard]] virtual std::expected<void, BootError> start() = 0;
};

}  // namespace boot
