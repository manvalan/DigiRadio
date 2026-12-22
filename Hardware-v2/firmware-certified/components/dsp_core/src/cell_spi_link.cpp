// uses-cert: stamp-file GOLD 9397-F971-9954-93D6
/// @file
/// SPI over the cells of the writer program.

#include "dsp/cell_spi_link.hpp"

#include <algorithm>

#include "dsp/dsp_constants.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD BD1E-8472-E31F-B092
std::expected<void, U14Error> CellSpiLink::receive(
    std::span<const std::uint8_t> command, std::span<std::uint8_t> reply)
{
    const auto done = select().and_then(
        [this, command, reply] { return transfer(command, reply); });
    const auto released = drive(cells_.ss, LineLevel::High);
    return done ? released : done;
}

/// Starts from the idle lines, so that the select is a falling edge.
// uses-cert: stamp GOLD 8C5E-8172-0EFA-521D
std::expected<void, U14Error> CellSpiLink::select()
{
    return drive(cells_.ss, LineLevel::High)
        .and_then([this] { return drive(cells_.sclk, LineLevel::Low); })
        .and_then([this] { return drive(cells_.ss, LineLevel::Low); });
}

// uses-cert: stamp GOLD 1EC3-8600-9788-E127
std::expected<void, U14Error> CellSpiLink::transfer(
    std::span<const std::uint8_t> command, std::span<std::uint8_t> reply)
{
    for (const std::uint8_t byte : command) {
        if (const auto sent = exchange(byte); !sent) {
            return std::unexpected(sent.error());
        }
    }
    for (std::uint8_t& byte : reply) {
        const auto received = exchange(0);
        if (!received) {
            return std::unexpected(received.error());
        }
        byte = *received;
    }
    return {};
}

// uses-cert: stamp GOLD DE5A-7D30-CE88-9CE2
std::expected<std::uint8_t, U14Error> CellSpiLink::exchange(std::uint8_t out)
{
    std::uint8_t in = 0;
    for (unsigned left = kByteBits; left > 0; --left) {
        const auto level = ((out >> (left - 1)) & 1) != 0 ? LineLevel::High
                                                          : LineLevel::Low;
        const auto read = clockBit(level);
        if (!read) {
            return std::unexpected(read.error());
        }
        in = static_cast<std::uint8_t>(
            (in << 1) | (*read == LineLevel::High ? 1 : 0));
    }
    return in;
}

/// Data is set while the clock is low and sampled while it is high.
// uses-cert: stamp GOLD D4D5-51EA-CA68-AE7B
std::expected<LineLevel, U14Error> CellSpiLink::clockBit(LineLevel out)
{
    return drive(cells_.mosi, out)
        .and_then([this] { return drive(cells_.sclk, LineLevel::High); })
        .and_then([this] { return sample(cells_.miso); })
        .and_then([this](LineLevel in) {
            return drive(cells_.sclk, LineLevel::Low).transform(
                [in] { return in; });
        });
}

// uses-cert: stamp GOLD C763-DA5B-A933-B3E2
std::expected<void, U14Error> CellSpiLink::drive(
    CellAddress cell, LineLevel level)
{
    const auto word =
        cellBytes(level == LineLevel::High ? kWriterCellHigh : 0);
    if (!bus_.write(cell.value(), word)) {
        return std::unexpected(U14Error::Bus);
    }
    delay_.wait(core::Delay<core::us>{kU14PinSettleUs});
    return {};
}

/// Any bit set in the cell is a high pin.
// uses-cert: stamp GOLD 42EC-C7FD-6AA1-0793
std::expected<LineLevel, U14Error> CellSpiLink::sample(CellAddress cell)
{
    std::array<std::uint8_t, kCellBytes> word{};
    if (!bus_.read(cell.value(), word)) {
        return std::unexpected(U14Error::Bus);
    }
    const bool low = std::ranges::all_of(
        word, [](std::uint8_t byte) { return byte == 0; });
    return low ? LineLevel::Low : LineLevel::High;
}

}  // namespace dsp
