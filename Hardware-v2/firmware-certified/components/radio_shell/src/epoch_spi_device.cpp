// uses-cert: stamp-file GOLD 91EA-2A07-D42C-249E
/// @file
/// The SPI device of the chip, opened again after every power-on.

#include "radio_shell/epoch_spi_device.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD C967-E36E-CB1B-ABF3
EpochSpiDevice::EpochSpiDevice(IReopenableSpi& bus,
                               const radio::IAnalogState& analog) noexcept
    : bus_(bus), analog_(analog)
{
}

// uses-cert: stamp GOLD 0307-F83E-D2E0-79CA
platform::PlatformResult<std::size_t> EpochSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    const auto ready = follow();
    if (!ready) {
        return std::unexpected(ready.error());
    }
    return bus_.transfer(out, in);
}

// uses-cert: stamp GOLD 60EF-5E0D-E4C1-7EE4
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
