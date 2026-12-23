// uses-cert: stamp-file GOLD 4999-6459-2686-FE74
/// @file
/// The single owner of the SPI host that the radio and the DSP share.

#include "platform/shared_spi_bus.hpp"

namespace platform {

// uses-cert: stamp GOLD 76A2-6931-3533-8C49
SharedSpiBus::SharedSpiBus(const SharedSpiSeams& seams,
                           const SharedSpiWiring& wiring) noexcept
    : power_(seams.power), session_(seams.api, wiring)
{
}

// uses-cert: stamp GOLD 43C1-9BB4-324D-3D6A
PlatformResult<core::Size<core::bytes>> SharedSpiBus::transfer(
    SpiAudioChip chip, const SpiFrame& frame)
{
    const std::scoped_lock guard(lock_);
    const auto ready = follow();
    if (!ready) {
        return std::unexpected(ready.error());
    }
    return session_.transfer(chip, frame);
}

// uses-cert: stamp GOLD 82BD-66C2-B26B-0824
PlatformStatus SharedSpiBus::follow()
{
    // The epoch is read first: a power cycle in between reopens again.
    const core::PowerEpoch now = power_.powerEpoch();
    if (!power_.analogOn()) {
        return std::unexpected(PlatformError::NotPowered);
    }
    if (opened_ == now) {
        return {};
    }
    opened_.reset();
    const auto reopened = session_.reopen();
    if (reopened) {
        opened_ = now;
    }
    return reopened;
}

// uses-cert: stamp GOLD 19ED-5FEC-BA7E-BFD1
SharedSpiDevice::SharedSpiDevice(SharedSpiBus& bus,
                                 SpiAudioChip chip) noexcept
    : bus_(bus), chip_(chip)
{
}

// uses-cert: stamp GOLD 20DC-EA90-FB51-FF19
PlatformResult<core::Size<core::bytes>> SharedSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    return bus_.transfer(chip_, {out, in});
}

}  // namespace platform
