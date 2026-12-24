// uses-cert: stamp-file GOLD 05E3-D251-9F6F-E475
/// @file
/// The gated bus.

#include "radio/gated_spi_device.hpp"

namespace radio {

// uses-cert: stamp GOLD C09E-0D26-7AA0-2197
GatedSpiDevice::GatedSpiDevice(platform::ISpiDevice& bus,
                               const AnalogWindow& window) noexcept
    : bus_(bus), window_(window)
{
}

// uses-cert: stamp GOLD BB6B-E8C8-E25C-6428
platform::PlatformResult<core::Size<core::bytes>> GatedSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    if (!window_.isUsable()) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return bus_.transfer(out, in);
}

}  // namespace radio
