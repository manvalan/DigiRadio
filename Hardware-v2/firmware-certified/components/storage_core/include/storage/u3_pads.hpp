// uses-cert: stamp-file GOLD 204B-1C31-DB8A-FE5A
/// @file
/// Seam to the pads of U3, which come out of reset as JTAG lines.
#pragma once

#include "platform/platform_error.hpp"

namespace storage {

/// The four pads wired to U3.
// uses-cert: stamp GOLD 2958-5896-957F-DD04
class IU3Pads {
public:
    /// Lets the concrete object release its resources.
    virtual ~IU3Pads() = default;

    /// Puts the pads back to plain GPIO, so that SPI3 may take them.
    [[nodiscard]] virtual platform::PlatformStatus release() = 0;

protected:
    /// Only concrete objects are built.
    IU3Pads() = default;
    IU3Pads(const IU3Pads&) = delete;
    IU3Pads& operator=(const IU3Pads&) = delete;
};

}  // namespace storage
