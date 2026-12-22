// uses-cert: stamp-file GOLD 7A74-DE7A-54AD-DAE9
/// @file
/// The gated bus.

#include "radio/gated_spi_device.hpp"

namespace radio {

// uses-cert: stamp GOLD 003D-45A9-03A2-2673
GatedSpiDevice::GatedSpiDevice(platform::ISpiDevice& bus,
                               const AnalogWindow& window) noexcept
    : bus_(bus), window_(window)
{
}

// uses-cert: stamp GOLD 6B3B-2D41-01D1-4F7F
platform::PlatformResult<core::Size<core::bytes>> GatedSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    if (!window_.isUsable()) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return bus_.transfer(out, in);
}

}  // namespace radio
