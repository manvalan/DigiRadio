// uses-cert: stamp-file GOLD B623-F95D-300F-B6E1
/// @file
/// Host tests of the SPI over the writer cells, against a slave that watches
/// the levels written to them.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <map>

#include "dsp/cell_spi_link.hpp"
#include "u14_test_constants.hpp"
#include "u14_test_data.hpp"

namespace {

using dsp::test::Buffer;

/// A mode 0 slave behind the four cells: it samples data on each rising
/// edge and answers with the bits of the reply after the command.
// uses-cert: stamp GOLD 1CBF-AFBF-B140-098E
class CellSlave : public dsp::IAdauBus {
public:
    // uses-cert: stamp GOLD 2AF6-BDFA-E713-5FCC
    std::expected<void, dsp::DspError> write(std::uint16_t address,
        std::span<const std::uint8_t> data) override
    {
        if (++writes == failAt) {
            return std::unexpected(dsp::DspError::Spi);
        }
        const bool high = std::ranges::any_of(
            data, [](std::uint8_t byte) { return byte != 0; });
        if (address == dsp::kWriterCellSclk && high && !levels[address]) {
            clockIn();
        }
        levels[address] = high;
        return {};
    }

    // uses-cert: stamp GOLD FB9D-02E3-8DE8-4F7C
    std::expected<void, dsp::DspError> read(
        std::uint16_t /*address*/, std::span<std::uint8_t> out) override
    {
        std::ranges::fill(out, 0);
        out.back() = replyBit();
        return {};
    }

    /// Levels of the cells, by address.
    std::map<std::uint16_t, bool> levels;
    /// Bytes seen on the data line.
    Buffer received;
    /// Bytes sent back after the command bytes.
    Buffer reply;
    /// Bytes of the command before the reply starts.
    std::size_t commandBytes = 0;
    /// Rising edges seen.
    std::size_t edges = 0;
    /// Cell writes seen and the ordinal of the one that fails.
    std::size_t writes = 0;
    std::size_t failAt = 0;

private:
    // uses-cert: stamp GOLD B291-1F43-FE93-8F8C
    void clockIn()
    {
        if (edges % dsp::kByteBits == 0) {
            received.push_back(0);
        }
        received.back() = static_cast<std::uint8_t>(
            (received.back() << 1) | (levels[dsp::kWriterCellMosi] ? 1 : 0));
        ++edges;
    }

    // uses-cert: stamp GOLD 28CF-4DD7-21CE-38F4
    std::uint8_t replyBit() const
    {
        const std::size_t bit = edges - 1 - commandBytes * dsp::kByteBits;
        if (bit >= reply.size() * dsp::kByteBits) {
            return 0;
        }
        const unsigned shift =
            dsp::kByteBits - 1 - bit % dsp::kByteBits;
        return (reply[bit / dsp::kByteBits] >> shift) & 1;
    }
};

/// The link over the slave.
// uses-cert: stamp GOLD D307-9BCA-470C-FF36
struct Wire {
    CellSlave slave;
    dsp::fakes::CallLog log;
    dsp::fakes::FakeDelay delay{log};
    dsp::CellSpiLink link{slave, delay, dsp::kWriterCells};
};

}  // namespace

/// Command and reply cross the wire bit by bit, and the select ends high.
// uses-cert: stamp GOLD 60A4-CDC1-8D6E-A967
TEST(CellSpiLink, ExchangesBytesMostSignificantBitFirst)
{
    Wire wire;
    wire.slave.commandBytes = dsp::test::kRdidCommand.size();
    wire.slave.reply = {dsp::test::kPatternByte};
    std::array<std::uint8_t, 1> reply{};
    ASSERT_TRUE(wire.link.receive(dsp::test::kRdidCommand, reply));
    EXPECT_EQ(reply[0], dsp::test::kPatternByte);
    Buffer sent = dsp::test::kRdidCommand;
    sent.push_back(0);
    EXPECT_EQ(wire.slave.received, sent);
    EXPECT_TRUE(wire.slave.levels[dsp::kWriterCellSs]);
    EXPECT_FALSE(wire.slave.levels[dsp::kWriterCellSclk]);
}

/// Every level change is followed by the settle wait of one sample.
// uses-cert: stamp GOLD 0152-0D33-EAE9-42D8
TEST(CellSpiLink, WaitsAfterEveryLevelChange)
{
    Wire wire;
    ASSERT_TRUE(wire.link.receive(dsp::test::kStatusCommand, {}));
    EXPECT_EQ(wire.log.size(), wire.slave.writes);
    EXPECT_EQ(wire.log.front(), dsp::test::kSettleLog);
}

/// A bus error ends the transfer with the slave select raised.
// uses-cert: stamp GOLD EB89-3E5C-4A3E-1B00
TEST(CellSpiLink, ABusErrorStillReleasesTheChip)
{
    Wire wire;
    wire.slave.failAt = dsp::test::kFailedCellWrite;
    const auto done = wire.link.receive(dsp::test::kRdidCommand, {});
    EXPECT_EQ(done.error(), dsp::U14Error::Bus);
    EXPECT_EQ(wire.slave.writes, dsp::test::kFailedCellWrite + 1);
    EXPECT_TRUE(wire.slave.levels[dsp::kWriterCellSs]);
}

/// The cells are those of the export of the writer project.
// uses-cert: stamp GOLD 1C1A-8281-2ECE-C971
TEST(CellSpiLink, UsesTheCellsOfTheWriterExport)
{
    const Buffer text = dsp::test::fileBytes(EEPROM_WRITER_PARAM_PATH);
    const std::string params{text.begin(), text.end()};
    // The data input is a DSP readback block, the outputs are DC inputs.
    const std::array cells{
        std::pair{"SS_DCVALUE", dsp::kWriterCells.ss},
        std::pair{"MOSI_DCVALUE", dsp::kWriterCells.mosi},
        std::pair{"SCLK_DCVALUE", dsp::kWriterCells.sclk},
        std::pair{"MISO_VALUE", dsp::kWriterCells.miso}};
    for (const auto& [name, cell] : cells) {
        const std::string define =
            std::string{"MOD_CELL_"} + name + "_ADDR";
        const auto at = params.find(define);
        ASSERT_NE(at, std::string::npos) << name;
        EXPECT_EQ(std::stoi(params.substr(at + define.size())),
            cell.value()) << name;
    }
}
