// uses-cert: stamp-file GOLD 649A-CE7C-47BD-DCAE
/// @file
/// SPI mode 0 master over four cells of the writer program, which passes them
/// to MP0-MP3, where U14 is wired.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "core/ids.hpp"
#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/u14_constants.hpp"
#include "dsp/u14_link.hpp"

namespace dsp {

/// The chip whose cells are addressed.
// uses-cert: stamp GOLD 4B06-A0D8-08A0-099A
struct Adau1452Chip {
    /// Width of an address.
    using RegisterRep = std::uint16_t;
    /// Width of a register.
    using ValueRep = std::uint16_t;
};

/// Address of a parameter cell of the ADAU1452.
using CellAddress = core::RegisterAddress<Adau1452Chip>;

/// The four cells behind the SPI lines of U14.
// uses-cert: stamp GOLD E7E6-C17F-C76B-4607
struct WriterCells {
    /// Slave select.
    CellAddress ss;
    /// Data to the EEPROM.
    CellAddress mosi;
    /// Clock.
    CellAddress sclk;
    /// Data from the EEPROM.
    CellAddress miso;
};

/// The cells of the committed writer program.
constexpr WriterCells kWriterCells{CellAddress{kWriterCellSs},
    CellAddress{kWriterCellMosi}, CellAddress{kWriterCellSclk},
    CellAddress{kWriterCellMiso}};

/// Level of one line.
enum class LineLevel : std::uint8_t { Low, High };

/// Bit-bangs a transaction, one cell write for each level change. It works
/// only while the writer program runs.
// uses-cert: stamp GOLD 2E5B-6500-0493-F9E7
class CellSpiLink final : public IU14Link {
public:
    /// Uses the bus and the delay, which must outlive this object.
    // uses-cert: stamp GOLD 8E2A-910D-C463-100C
    CellSpiLink(IAdauBus& bus, IDspDelay& delay, WriterCells cells) noexcept
        : bus_(bus), delay_(delay), cells_(cells) {}

    /// Mode 0, most significant bit first. The slave select is raised again
    /// even when the transfer fails.
    [[nodiscard]] std::expected<void, U14Error> receive(
        std::span<const std::uint8_t> command,
        std::span<std::uint8_t> reply) override;

private:
    std::expected<void, U14Error> select();
    std::expected<void, U14Error> transfer(
        std::span<const std::uint8_t> command,
        std::span<std::uint8_t> reply);
    std::expected<std::uint8_t, U14Error> exchange(std::uint8_t out);
    std::expected<LineLevel, U14Error> clockBit(LineLevel out);
    std::expected<void, U14Error> drive(CellAddress cell, LineLevel level);
    std::expected<LineLevel, U14Error> sample(CellAddress cell);

    IAdauBus& bus_;
    IDspDelay& delay_;
    WriterCells cells_;
};

}  // namespace dsp
