// uses-cert: stamp-file GOLD 9ED1-4552-7024-5FF2
/// @file
/// Port to the ADAU1452 SPI slave port.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Transfers on the chip. One call is one transfer: the header of spiHeader()
/// followed by the data, built by the adapter.
// uses-cert: stamp GOLD 9A3F-2E49-7809-E4A8
class IAdauBus {
public:
    /// Lets the concrete bus release its resources.
    virtual ~IAdauBus() = default;

    /// Writes the bytes starting at the register or memory address.
    virtual std::expected<void, DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) = 0;

    /// Fills the buffer with the bytes starting at the address.
    virtual std::expected<void, DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) = 0;
};

}  // namespace dsp
