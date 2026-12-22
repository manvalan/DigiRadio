// uses-cert: stamp-file GOLD B6DC-C64F-C5D3-0BCB
/// @file
/// The SPI device of the chip, opened again after every power-on.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "platform/spi_device.hpp"
#include "radio/analog_state.hpp"

namespace radio_shell {

/// A device whose bus can be taken down and set up again, pins included.
// uses-cert: stamp GOLD E8A8-A035-A19B-5E2B
class IReopenableSpi : public platform::ISpiDevice {
public:
    /// Sets up the bus and the device, taking them down first when open.
    [[nodiscard]] virtual platform::PlatformStatus reopen() = 0;
};

/// The analog gate floats the SPI pins when it cuts the power, so the bus is
/// set up again before the first transfer of each power-on. It does not ask
/// whether the power is on: put it behind a GatedSpiDevice.
// uses-cert: stamp GOLD 203D-3CBF-5E61-7564
class EpochSpiDevice final : public platform::ISpiDevice {
public:
    /// Both must outlive this one. No pin is touched before a transfer.
    EpochSpiDevice(IReopenableSpi& bus,
                   const radio::IAnalogState& analog) noexcept;

    /// One frame, after the reopening when the power-on is a new one.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    /// Reopens the bus when it is not of the power-on of now.
    [[nodiscard]] platform::PlatformStatus follow();

    IReopenableSpi& bus_;
    const radio::IAnalogState& analog_;
    std::optional<std::uint32_t> opened_;
};

}  // namespace radio_shell
