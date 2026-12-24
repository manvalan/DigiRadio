// uses-cert: stamp-file GOLD 1205-5277-C8B8-72B5
/// @file
/// Port to the ADAU1452 SPI slave port, over the board SPI device.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/spi_frame.hpp"
#include "platform/spi_device.hpp"

namespace dsp {

/// Sends each call as one transfer, so one chip select assertion. The device
/// is full duplex: the byte at a position of the reply is received while the
/// byte at that position is clocked out. A read therefore clocks the header
/// and then zeros, and drops what arrived under the header. The frames live
/// in the object: use one bus from one task at a time.
// uses-cert: stamp GOLD A8F1-2D1B-2E6B-2C13
class SpiAdauBus final : public IAdauBus {
public:
    /// The device must outlive the bus.
    explicit SpiAdauBus(platform::ISpiDevice& device) noexcept;

    /// BadArgument, without using the device, when data is longer than
    /// kBlockMaxBytes: a transfer is never split here.
    std::expected<void, DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) override;

    /// BadArgument as for write. Spi when fewer bytes than the header and
    /// out arrive; out is changed only on success.
    std::expected<void, DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override;

private:
    /// Puts the header of a transfer at the start of the outgoing frame.
    void putHeader(SpiOp op, std::uint16_t address);

    platform::ISpiDevice& device_;
    std::array<std::uint8_t, kFrameMaxBytes> outgoing_{};
    std::array<std::uint8_t, kFrameMaxBytes> incoming_{};
};

}  // namespace dsp
