// uses-cert: stamp-file GOLD 03CA-7564-A62A-50D8
/// @file
/// The bus to the chip, used only while the analog side allows it.
#pragma once

#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "platform/spi_device.hpp"
#include "radio/analog_window.hpp"

namespace radio {

/// The SPI device of the chip behind the analog window, read again at every
/// transfer: NotPowered, without touching the bus, when the section is off
/// or was powered again.
// uses-cert: stamp GOLD AF88-B9A1-FB81-0CB9
class GatedSpiDevice final : public platform::ISpiDevice {
public:
    /// Both must outlive the gate.
    GatedSpiDevice(platform::ISpiDevice& bus,
                   const AnalogWindow& window) noexcept;

    /// One frame, when the window allows it.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    platform::ISpiDevice& bus_;
    const AnalogWindow& window_;
};

}  // namespace radio
