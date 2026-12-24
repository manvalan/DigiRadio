// uses-cert: stamp-file GOLD F0CB-EAB0-35E2-E045
/// @file
/// The single owner of the SPI host that the radio and the DSP share.

#include "platform/shared_spi_bus.hpp"

namespace platform {

// uses-cert: stamp GOLD F582-6525-5002-E905
SharedSpiBus::SharedSpiBus(const SharedSpiSeams& seams,
                           const SharedSpiWiring& wiring) noexcept
    : power_(seams.power), session_(seams.api, wiring)
{
}

// uses-cert: stamp GOLD 45B3-8010-C126-0EDA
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

// uses-cert: stamp GOLD 2815-C428-A336-E705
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

// uses-cert: stamp GOLD DB95-2FCD-7FC0-4628
SharedSpiDevice::SharedSpiDevice(SharedSpiBus& bus,
                                 SpiAudioChip chip) noexcept
    : bus_(bus), chip_(chip)
{
}

// uses-cert: stamp GOLD 2D33-EE5A-5BB8-699F
PlatformResult<core::Size<core::bytes>> SharedSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    return bus_.transfer(chip_, {out, in});
}

}  // namespace platform
