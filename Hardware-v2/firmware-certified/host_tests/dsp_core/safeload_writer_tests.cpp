// uses-cert: stamp-file GOLD 5B02-5C48-6147-5478
/// @file
/// Host tests of the safeload writer.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/safeload_writer.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "fakes.hpp"

namespace {

/// The writer on fake ports.
// uses-cert: stamp GOLD D00D-FEC0-5308-136E
struct Bench {
    /// Shared call log.
    dsp::fakes::CallLog log;
    /// Recording bus.
    dsp::fakes::FakeAdauBus bus{log};
    /// Recording delay.
    dsp::fakes::FakeDelay delay{log};
    /// Writer under test.
    dsp::SafeloadWriter writer{bus, delay};
};

/// Checks one bus write.
// uses-cert: stamp GOLD 17E1-6579-F5F2-0EEC
void expectBus(const dsp::fakes::BusWrite& write, std::uint16_t address,
               const std::array<std::uint8_t, dsp::kCellBytes>& bytes)
{
    EXPECT_EQ(write.address, address);
    EXPECT_EQ(write.data,
              std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
}

/// The call log of a successful one-word safeload.
// uses-cert: stamp GOLD 8756-88EF-3FC8-9721
dsp::fakes::CallLog oneSafeloadLog()
{
    return {"bus.write", "bus.write", "bus.write",
            "delay.wait " + std::to_string(dsp::test::kSettleWaitMs)};
}

}  // namespace

/// Data, target and count go out as 4-byte writes, then one frame passes.
// uses-cert: stamp GOLD EA2E-1389-420F-C1AB
TEST(SafeloadWriter, WritesThePlanInOrderThenWaits)
{
    Bench bench;
    const std::array words{dsp::test::kPositiveCell};
    const auto plan =
        dsp::planSafeload(dsp::test::kSafeloadParameter, words);
    ASSERT_TRUE(plan);
    ASSERT_TRUE(bench.writer.apply(*plan));
    const auto& writes = bench.bus.writes();
    ASSERT_EQ(writes.size(), dsp::test::kWritesPerSafeload);
    expectBus(writes[0], dsp::test::kSafeloadDataAddress,
              dsp::test::kPositiveCellBytes);
    expectBus(writes[1], dsp::test::kSafeloadTargetAddress,
              dsp::test::kParameterBytes);
    expectBus(writes[2], dsp::test::kSafeloadCountAddress,
              dsp::test::kOneWordBytes);
    EXPECT_EQ(bench.log, oneSafeloadLog());
}

/// A single cell is loaded with a one-word plan.
// uses-cert: stamp GOLD 3FBB-795D-810B-0A80
TEST(SafeloadWriter, WritesOneWord)
{
    Bench bench;
    ASSERT_TRUE(bench.writer.writeWord(
        dsp::test::kSafeloadParameter, dsp::test::kUnityCell));
    ASSERT_EQ(bench.bus.writes().size(), dsp::test::kWritesPerSafeload);
    expectBus(bench.bus.writes()[0], dsp::test::kSafeloadDataAddress,
              dsp::test::kUnityCellBytes);
}

/// The first bus error ends the safeload: no trigger and no wait.
// uses-cert: stamp GOLD 7DD1-6EE4-7A9C-C637
TEST(SafeloadWriter, StopsAtTheFirstBusError)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kSecondCall);
    const auto done = bench.writer.writeWord(
        dsp::test::kSafeloadParameter, dsp::test::kUnityCell);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(bench.log,
              (dsp::fakes::CallLog{"bus.write", "bus.write"}));
}

/// A stereo pair is two safeloads, left first.
// uses-cert: stamp GOLD 59A0-54E4-CAAC-B63A
TEST(SafeloadWriter, WritesAStereoPairLeftThenRight)
{
    Bench bench;
    const dsp::StereoCells cells{dsp::test::kSourceMuteLeftCellV6,
                                 dsp::test::kSourceMuteRightCellV6};
    ASSERT_TRUE(bench.writer.writeStereo(cells, dsp::test::kUnityCell));
    ASSERT_EQ(bench.bus.writes().size(), 2 * dsp::test::kWritesPerSafeload);
}

/// A failed left channel leaves the right one untouched.
// uses-cert: stamp GOLD 2EE1-2152-C7AB-58B0
TEST(SafeloadWriter, FailedLeftChannelSkipsTheRight)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kFirstCall);
    const dsp::StereoCells cells{dsp::test::kSourceMuteLeftCellV6,
                                 dsp::test::kSourceMuteRightCellV6};
    EXPECT_FALSE(bench.writer.writeStereo(cells, dsp::test::kUnityCell));
    EXPECT_EQ(bench.bus.writes().size(), 1U);
}
