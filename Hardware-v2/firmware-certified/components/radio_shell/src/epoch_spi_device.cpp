// uses-cert: stamp-file GOLD 7192-27D8-3510-29A8
/// @file
/// The SPI device of the chip, opened again after every power-on.

#include "radio_shell/epoch_spi_device.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD AB9C-9C86-258E-3379
EpochSpiDevice::EpochSpiDevice(IReopenableSpi& bus,
                               const radio::IAnalogState& analog) noexcept
    : bus_(bus), analog_(analog)
{
}

platform::PlatformResult<core::Size<core::bytes>>
// uses-cert: stamp GOLD CE87-5A00-7E30-25F5
EpochSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    const auto ready = follow();
    if (!ready) {
        return std::unexpected(ready.error());
    }
    return bus_.transfer(out, in);
}

// uses-cert: stamp GOLD 5FC0-CE62-BAB3-F987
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
