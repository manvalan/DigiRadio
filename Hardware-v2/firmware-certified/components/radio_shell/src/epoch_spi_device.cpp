// uses-cert: stamp-file GOLD A4E0-6DA0-C31B-B444
/// @file
/// The SPI device of the chip, opened again after every power-on.

#include "radio_shell/epoch_spi_device.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 4FDC-12C6-3D42-3C62
EpochSpiDevice::EpochSpiDevice(IReopenableSpi& bus,
                               const radio::IAnalogState& analog) noexcept
    : bus_(bus), analog_(analog)
{
}

platform::PlatformResult<core::Size<core::bytes>>
// uses-cert: stamp GOLD E18B-9F4C-967A-2336
EpochSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    const auto ready = follow();
    if (!ready) {
        return std::unexpected(ready.error());
    }
    return bus_.transfer(out, in);
}

// uses-cert: stamp GOLD 751E-5CA9-642D-48D8
platform::PlatformStatus EpochSpiDevice::follow()
{
    const std::uint32_t now = analog_.powerCycles();
    if (opened_ == now) {
        return {};
    }
    const auto reopened = bus_.reopen();
    if (reopened) {
        opened_ = now;
    }
    return reopened;
}

}  // namespace radio_shell
