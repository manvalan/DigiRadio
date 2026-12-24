// uses-cert: stamp-file GOLD A601-6787-8E9D-2AE3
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
// uses-cert: stamp GOLD 4989-80A8-D0DE-96A3
class CellSlave : public dsp::IAdauBus {
public:
    // uses-cert: stamp GOLD 41BE-AB28-BECD-E670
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

    // uses-cert: stamp GOLD B28B-594A-CFCE-8D96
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
    // uses-cert: stamp GOLD D667-59F3-4189-8640
    void clockIn()
    {
        if (edges % dsp::kByteBits == 0) {
            received.push_back(0);
        }
        received.back() = static_cast<std::uint8_t>(
            (received.back() << 1) | (levels[dsp::kWriterCellMosi] ? 1 : 0));
        ++edges;
    }

    // uses-cert: stamp GOLD 1F5E-A131-BF27-642F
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
// uses-cert: stamp GOLD B0EF-5519-8190-61DF
struct Wire {
    CellSlave slave;
    dsp::fakes::CallLog log;
    dsp::fakes::FakeDelay delay{log};
    dsp::CellSpiLink link{slave, delay, dsp::kWriterCells};
};

}  // namespace

/// Command and reply cross the wire bit by bit, and the select ends high.
// uses-cert: stamp GOLD 8457-BB13-0DD2-CA67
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
// uses-cert: stamp GOLD 9EB8-5EBD-21B8-3721
TEST(CellSpiLink, WaitsAfterEveryLevelChange)
{
    Wire wire;
    ASSERT_TRUE(wire.link.receive(dsp::test::kStatusCommand, {}));
    EXPECT_EQ(wire.log.size(), wire.slave.writes);
    EXPECT_EQ(wire.log.front(), dsp::test::kSettleLog);
}

/// A bus error ends the transfer with the slave select raised.
// uses-cert: stamp GOLD BB24-A035-91DA-D2B0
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
// uses-cert: stamp GOLD C649-06A6-8AB9-E2D0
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
