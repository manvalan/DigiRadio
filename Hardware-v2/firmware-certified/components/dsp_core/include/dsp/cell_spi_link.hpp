// uses-cert: stamp-file GOLD 5E3C-DD42-2CFD-1F42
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
// uses-cert: stamp GOLD 7084-B5D8-720B-3BA1
struct Adau1452Chip {
    /// Width of an address.
    using RegisterRep = std::uint16_t;
    /// Width of a register.
    using ValueRep = std::uint16_t;
};

/// Address of a parameter cell of the ADAU1452.
using CellAddress = core::RegisterAddress<Adau1452Chip>;

/// The four cells behind the SPI lines of U14.
// uses-cert: stamp GOLD 3B6A-612F-124D-C2C7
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
// uses-cert: stamp GOLD 22EE-A19C-38A7-DF5D
class CellSpiLink final : public IU14Link {
public:
    /// Uses the bus and the delay, which must outlive this object.
    // uses-cert: stamp GOLD 951A-72A5-C97A-17D0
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
