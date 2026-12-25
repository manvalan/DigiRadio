// uses-cert: stamp-file GOLD CC09-22A9-E3E5-A0C7
/// @file
/// The download of program v6 as the firmware makes it: the master volume,
/// shipped above silence, reaches the chip silent.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "dsp/dsp_constants.hpp"
#include "service_bench.hpp"
#include "v6_cell_test_constants.hpp"

namespace {

/// The bytes the last block write gave that cell, if any did.
// uses-cert: stamp GOLD 6BE2-2A1E-A41C-EB0A
std::optional<std::vector<std::uint8_t>> downloaded(
    const dsp::fakes::FakeAdauBus& bus, std::uint16_t cell)
{
    std::optional<std::vector<std::uint8_t>> found;
    for (const auto& write : bus.writes()) {
        const std::size_t cells = write.data.size() / dsp::kCellBytes;
        if (write.address <= cell && cell < write.address + cells) {
            const auto first = write.data.begin()
                + static_cast<std::ptrdiff_t>(
                    (cell - write.address) * dsp::kCellBytes);
            found.emplace(first, first + dsp::kCellBytes);
        }
    }
    return found;
}

}  // namespace

/// Both channels of the master volume are silent after the download.
// uses-cert: stamp GOLD 431D-4A44-B1FA-6567
TEST(V6Start, TheDownloadLeavesTheMasterVolumeSilent)
{
    dsp::test::Bench bench;
    bench.step();
    ASSERT_EQ(bench.service.state(), dsp::DspState::Running);
    const std::vector<std::uint8_t> silent(dsp::kCellBytes, 0);
    EXPECT_EQ(downloaded(bench.board.bus, dsp::test::kMasterVolLeftCellV6),
              silent);
    EXPECT_EQ(downloaded(bench.board.bus, dsp::test::kMasterVolRightCellV6),
              silent);
}
