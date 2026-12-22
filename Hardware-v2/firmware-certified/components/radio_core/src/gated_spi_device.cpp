// uses-cert: stamp-file GOLD DCB8-C9DB-B735-079A
/// @file
/// The gated bus.

#include "radio/gated_spi_device.hpp"

namespace radio {

// uses-cert: stamp GOLD 0711-12ED-8973-274D
GatedSpiDevice::GatedSpiDevice(platform::ISpiDevice& bus,
                               const AnalogWindow& window) noexcept
    : bus_(bus), window_(window)
{
}

// uses-cert: stamp GOLD 809A-2EDE-D707-524B
platform::PlatformResult<std::size_t> GatedSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    if (!window_.isUsable()) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return bus_.transfer(out, in);
}

}  // namespace radio
