// uses-cert: stamp-file GOLD A73F-1CE5-2A7B-9F06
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
// uses-cert: stamp GOLD B49C-8279-4F1B-1F22
class EpochSpiDevice final : public platform::ISpiDevice {
public:
    /// Both must outlive this one. No pin is touched before a transfer.
    EpochSpiDevice(IReopenableSpi& bus,
                   const radio::IAnalogState& analog) noexcept;

    /// One frame, after the reopening when the power-on is a new one.
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override;

private:
    /// Reopens the bus when it is not of the power-on of now.
    [[nodiscard]] platform::PlatformStatus follow();

    IReopenableSpi& bus_;
    const radio::IAnalogState& analog_;
    std::optional<core::PowerEpoch> opened_;
};

}  // namespace radio_shell
