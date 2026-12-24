// uses-cert: stamp-file GOLD 59EE-E0F1-C2F7-3332
/// @file
/// SPI over the cells of the writer program.

#include "dsp/cell_spi_link.hpp"

#include <algorithm>

#include "dsp/dsp_constants.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD 639B-8512-ABE6-BBD5
std::expected<void, U14Error> CellSpiLink::receive(
    std::span<const std::uint8_t> command, std::span<std::uint8_t> reply)
{
    const auto done = select().and_then(
        [this, command, reply] { return transfer(command, reply); });
    const auto released = drive(cells_.ss, LineLevel::High);
    return done ? released : done;
}

/// Starts from the idle lines, so that the select is a falling edge.
// uses-cert: stamp GOLD E72D-5E24-3C8F-5C8C
std::expected<void, U14Error> CellSpiLink::select()
{
    return drive(cells_.ss, LineLevel::High)
        .and_then([this] { return drive(cells_.sclk, LineLevel::Low); })
        .and_then([this] { return drive(cells_.ss, LineLevel::Low); });
}

// uses-cert: stamp GOLD 40C1-3C19-99F2-FA85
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

// uses-cert: stamp GOLD 6996-9973-0020-5CC8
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
// uses-cert: stamp GOLD FF70-7C69-5179-3588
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

// uses-cert: stamp GOLD 907A-8F5A-825E-51D8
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
// uses-cert: stamp GOLD 8DD3-5FAD-0F5A-2757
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
