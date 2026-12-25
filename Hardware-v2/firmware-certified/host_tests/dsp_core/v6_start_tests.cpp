// uses-cert: stamp-file GOLD 19AC-477E-4F67-91D4
/// @file
/// The download of program v6 as the firmware makes it: the master volume,
/// shipped above silence, reaches the chip silent.

#include <gtest/gtest.h>

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

#include "dsp/audio_controls.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/core_probe.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/fixed_point.hpp"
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

/// The word the chip holds in the cell.
// uses-cert: stamp GOLD FFCF-6DB0-52F1-BC67
std::int32_t heldIn(dsp::test::Bench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// Transfers on the bus so far.
// uses-cert: stamp GOLD 1E60-5378-51E4-F38A
std::size_t transfers(const dsp::test::Bench& bench)
{
    const auto& log = bench.board.log;
    return static_cast<std::size_t>(std::ranges::count(log, "bus.write")
        + std::ranges::count(log, "bus.read"));
}

/// A volume command on the started program, to the lowest audible level.
// uses-cert: stamp GOLD 2563-8006-D2D1-B84A
bool askQuietestVolume(dsp::test::Bench& bench)
{
    dsp::AudioControls controls{
        {bench.parts.bus, bench.board.delay, bench.parts.probe}};
    return controls.setVolume(dsp::kMinVolumeDb).has_value();
}

/// The loudest the two channels of the master volume hold.
// uses-cert: stamp GOLD A87C-0995-D508-7DF0
std::int32_t loudestMaster(dsp::test::Bench& bench)
{
    return std::max(heldIn(bench, dsp::test::kMasterVolLeftCellV6),
                    heldIn(bench, dsp::test::kMasterVolRightCellV6));
}

/// A started program whose radio input was given a level below 0 dB.
// uses-cert: stamp GOLD BBBB-CE2B-AE7C-D1AE
void startWithRadioLevel(dsp::test::Bench& bench)
{
    bench.step();
    const auto level = *dsp::TrimGain::make(-dsp::test::kRadioCutDb);
    ASSERT_TRUE(bench.sound.desk.trim({dsp::TrimInput::Radio, level}));
}

}  // namespace

/// A level of the radio that cannot be written after a download does not
/// pass in silence: the setup fails, and the start with it, as for a strip.
// uses-cert: stamp GOLD 289F-B02A-937F-5EE9
TEST(V6Start, AFailedRadioLevelFailsTheSetup)
{
    dsp::test::Bench whole;
    startWithRadioLevel(whole);
    const std::size_t before = transfers(whole);
    ASSERT_TRUE(whole.sound.startup.apply());
    dsp::test::Bench bench;
    startWithRadioLevel(bench);
    // The level of the radio is the last thing the setup writes.
    bench.board.bus.failOnCall(transfers(whole) - before + transfers(bench));
    EXPECT_FALSE(bench.sound.startup.apply());
}

/// Before the first volume command the controls tell the level the export
/// ships, -30 dB.
// uses-cert: stamp GOLD D5E3-BA1B-B51D-DE77
TEST(V6Start, BeforeTheFirstRampTheVolumeIsTheShippedOne)
{
    dsp::test::Bench bench;
    const dsp::AudioControls controls{
        {bench.parts.bus, bench.board.delay, bench.parts.probe}};
    EXPECT_EQ(controls.volumeDb(), dsp::test::kShippedMasterDb);
}

/// After the whole start-up the radio input is open, as shipped: the silence
/// until the first command is the master volume's.
// uses-cert: stamp GOLD 6648-B2A4-ABCC-8DED
TEST(V6Start, AfterTheStartUpOnlyTheMasterVolumeKeepsTheOutputSilent)
{
    dsp::test::Bench bench;
    bench.step();
    ASSERT_EQ(bench.service.state(), dsp::DspState::Running);
    EXPECT_EQ(loudestMaster(bench), 0);
}

/// Whatever transfer of the first volume command fails, nothing above the
/// lowest audible level reaches the output.
// uses-cert: stamp GOLD 3836-59F6-0E24-1692
TEST(V6Start, AFailedFirstVolumeLeavesTheOutputSilent)
{
    dsp::test::Bench whole;
    whole.step();
    const std::size_t before = transfers(whole);
    ASSERT_TRUE(askQuietestVolume(whole));
    const std::size_t needed = transfers(whole) - before;
    const std::int32_t quietest =
        dsp::gainDbToFixed824(dsp::kMinVolumeDb).value();
    for (std::size_t failing = 1; failing <= needed; ++failing) {
        dsp::test::Bench bench;
        bench.step();
        bench.board.bus.failOnCall(transfers(bench) + failing);
        EXPECT_FALSE(askQuietestVolume(bench)) << failing;
        EXPECT_LE(loudestMaster(bench), quietest) << failing;
    }
}

/// Both channels of the master volume are silent after the download.
// uses-cert: stamp GOLD 8A5A-9416-A670-642F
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
