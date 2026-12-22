// uses-cert: stamp-file GOLD B24C-F066-8B08-CE86
/// @file
/// The bus to the chip, used only while the analog side allows it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/spi_device.hpp"
#include "radio/analog_window.hpp"

namespace radio {

/// The SPI device of the chip behind the analog window, read again at every
/// transfer: NotPowered, without touching the bus, when the section is off
/// or was powered again.
// uses-cert: stamp GOLD 057A-329A-B9FE-996C
class GatedSpiDevice final : public platform::ISpiDevice {
public:
    /// Both must outlive the gate.
    GatedSpiDevice(platform::ISpiDevice& bus,
                   const AnalogWindow& window) noexcept;

    /// One frame, when the window allows it.
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    platform::ISpiDevice& bus_;
    const AnalogWindow& window_;
};

}  // namespace radio
