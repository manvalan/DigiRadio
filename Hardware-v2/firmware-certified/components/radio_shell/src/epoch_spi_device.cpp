// uses-cert: stamp-file GOLD B1FD-FD3E-068C-809F
/// @file
/// The SPI device of the chip, opened again after every power-on.

#include "radio_shell/epoch_spi_device.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 0D51-7799-2A80-6401
EpochSpiDevice::EpochSpiDevice(IReopenableSpi& bus,
                               const radio::IAnalogState& analog) noexcept
    : bus_(bus), analog_(analog)
{
}

// uses-cert: stamp GOLD 49D4-B648-9CEE-1D76
platform::PlatformResult<std::size_t> EpochSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    const auto ready = follow();
    if (!ready) {
        return std::unexpected(ready.error());
    }
    return bus_.transfer(out, in);
}

// uses-cert: stamp GOLD EB5C-10D6-32C9-50B7
platform::PlatformStatus EpochSpiDevice::follow()
{
    const core::PowerEpoch now = analog_.powerCycles();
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
