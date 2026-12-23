// uses-cert: stamp-file GOLD 16E6-2C6E-CDEA-A87E
/// @file
/// Seam to the pads of U3, which come out of reset as JTAG lines.
#pragma once

#include "platform/platform_error.hpp"
#include "storage/u3_bit_bang.hpp"

namespace storage {

/// The four pads wired to U3.
// uses-cert: stamp GOLD 67ED-4935-F029-D88B
class IU3Pads {
public:
    /// Lets the concrete object release its resources.
    virtual ~IU3Pads() = default;

    /// Drives the pads by hand through recoverU3 and returns the sample of
    /// DO. Call it before release().
    [[nodiscard]] virtual platform::PlatformResult<DoSample> recover() = 0;

    /// Puts the pads back to plain GPIO, so that SPI3 may take them.
    [[nodiscard]] virtual platform::PlatformStatus release() = 0;

protected:
    /// Only concrete objects are built.
    IU3Pads() = default;
    IU3Pads(const IU3Pads&) = delete;
    IU3Pads& operator=(const IU3Pads&) = delete;
};

}  // namespace storage
