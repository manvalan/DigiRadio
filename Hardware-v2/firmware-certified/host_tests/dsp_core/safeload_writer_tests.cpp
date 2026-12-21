// uses-cert: stamp-file GOLD 827F-F386-BBDD-3105
/// @file
/// Host tests of the safeload writer.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/safeload_writer.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

/// The writer on fake ports.
// uses-cert: stamp GOLD 833F-4025-C114-2754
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
// uses-cert: stamp GOLD 5F9E-84FE-B3B6-9F98
void expectBus(const dsp::fakes::BusWrite& write, std::uint16_t address,
               const std::array<std::uint8_t, dsp::kCellBytes>& bytes)
{
    EXPECT_EQ(write.address, address);
    EXPECT_EQ(write.data,
              std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
}

/// The call log of a successful one-word safeload.
// uses-cert: stamp GOLD 7BD6-551C-7DE4-DEE3
dsp::fakes::CallLog oneSafeloadLog()
{
    return {"bus.write", "bus.write", "bus.write",
            "delay.wait " + std::to_string(dsp::test::kSettleWaitMs)};
}

}  // namespace

/// Data, target and count go out as 4-byte writes, then one frame passes.
// uses-cert: stamp GOLD 370B-0E58-6301-65FA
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
// uses-cert: stamp GOLD C220-9407-B7D2-7E83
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
// uses-cert: stamp GOLD D77E-9832-A50D-5E0D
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
// uses-cert: stamp GOLD 8233-0C6F-200E-04C5
TEST(SafeloadWriter, WritesAStereoPairLeftThenRight)
{
    Bench bench;
    const dsp::StereoCells cells{dsp::test::kSourceMuteLeftCell,
                                 dsp::test::kSourceMuteRightCell};
    ASSERT_TRUE(bench.writer.writeStereo(cells, dsp::test::kUnityCell));
    ASSERT_EQ(bench.bus.writes().size(), 2 * dsp::test::kWritesPerSafeload);
}

/// A failed left channel leaves the right one untouched.
// uses-cert: stamp GOLD 3B4B-D064-A01D-7683
TEST(SafeloadWriter, FailedLeftChannelSkipsTheRight)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kFirstCall);
    const dsp::StereoCells cells{dsp::test::kSourceMuteLeftCell,
                                 dsp::test::kSourceMuteRightCell};
    EXPECT_FALSE(bench.writer.writeStereo(cells, dsp::test::kUnityCell));
    EXPECT_EQ(bench.bus.writes().size(), 1U);
}
