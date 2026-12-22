// uses-cert: stamp-file GOLD 275A-FD72-FF71-E78C
/// @file
/// The calls of the SPI master driver on one host.
#pragma once

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform/spi_bus_types.hpp"

namespace platform {

/// One SPI host as its driver offers it. Not safe across tasks: its single
/// owner is SharedSpiBus.
// uses-cert: stamp GOLD 058F-3C67-E1FF-932A
class ISpiHostApi {
public:
    /// Lets the concrete driver release its resources.
    virtual ~ISpiHostApi() = default;

    /// Takes the pins and sets up the host.
    [[nodiscard]] virtual PlatformStatus initialize(
        const SpiBusSetup& setup) = 0;

    /// Releases the host; every device must have been removed.
    [[nodiscard]] virtual PlatformStatus release() = 0;

    /// Adds a device to the initialized host.
    [[nodiscard]] virtual PlatformResult<SpiHandleId> addDevice(
        const SpiDeviceConfig& config) = 0;

    /// Removes an added device.
    [[nodiscard]] virtual PlatformStatus removeDevice(SpiHandleId device) = 0;

    /// One frame on an added device; returns the bytes received.
    [[nodiscard]] virtual PlatformResult<core::Size<core::bytes>> transfer(
        SpiHandleId device, const SpiFrame& frame) = 0;
};

}  // namespace platform
