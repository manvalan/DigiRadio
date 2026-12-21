// uses-cert: stamp-file GOLD 651F-D216-7F87-2F0A
/// @file
/// Host tests of the 16-bit register access and of the run-state query.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/adau_registers.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/dsp_run_state.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

/// Register access and run state over a fake bus.
// uses-cert: stamp GOLD 746A-8A40-C065-6362
struct Bench {
    dsp::fakes::CallLog log;
    dsp::fakes::FakeAdauBus bus{log};
    dsp::AdauRegisters registers{bus};
    dsp::DspRunState state{registers};

    /// Makes the core status register read the given value.
    // uses-cert: stamp GOLD A2B7-962D-8FEE-626A
    void serveCoreStatus(std::uint16_t value)
    {
        bus.serve(dsp::kRegCoreStatus,
                  {static_cast<std::uint8_t>(value >> dsp::kByteBits),
                   static_cast<std::uint8_t>(value & dsp::kByteMask)});
    }
};

}  // namespace

/// A register write sends the high byte first.
// uses-cert: stamp GOLD 611F-3E6D-C905-98DE
TEST(AdauRegisters, WriteIsBigEndian)
{
    Bench bench;
    ASSERT_TRUE(bench.registers
                    .write16(dsp::test::kDistinctAddress,
                             dsp::test::kDistinctValue)
                    .has_value());
    ASSERT_EQ(bench.bus.writes().size(), 1U);
    const auto& write = bench.bus.writes().front();
    EXPECT_EQ(write.address, dsp::test::kDistinctAddress);
    EXPECT_EQ(write.data, (std::vector<std::uint8_t>{
                              dsp::test::kDistinctValueHigh,
                              dsp::test::kDistinctValueLow}));
}

/// A register read assembles the high byte first.
// uses-cert: stamp GOLD 0972-3C29-5D21-44F1
TEST(AdauRegisters, ReadIsBigEndian)
{
    Bench bench;
    bench.bus.serve(dsp::test::kDistinctAddress,
                    {dsp::test::kDistinctValueHigh,
                     dsp::test::kDistinctValueLow});
    const auto read = bench.registers.read16(dsp::test::kDistinctAddress);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(*read, dsp::test::kDistinctValue);
}

/// The raw value is returned: judging it is left to the health checks.
// uses-cert: stamp GOLD 1F67-B921-0E46-C7B4
TEST(AdauRegisters, ReadDoesNotFilterSilentValues)
{
    Bench bench;
    const auto read = bench.registers.read16(dsp::test::kDistinctAddress);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(*read, dsp::test::kSilentLow);
}

/// Bus failures keep their cause, in both directions.
// uses-cert: stamp GOLD 3301-B8EE-C70A-5BF5
TEST(AdauRegisters, BusFailureIsReturned)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kFirstCall);
    EXPECT_EQ(bench.registers.read16(dsp::test::kDistinctAddress).error(),
              dsp::DspError::Spi);
    bench.bus.failOnCall(dsp::test::kSecondCall);
    EXPECT_EQ(bench.registers.write16(dsp::test::kDistinctAddress, 0).error(),
              dsp::DspError::Spi);
}

/// Only the "running" status counts as running.
// uses-cert: stamp GOLD 5E81-AF5F-394F-B7C3
TEST(DspRunState, RunningOnlyOnTheRunningValue)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kCoreRunning);
    EXPECT_TRUE(bench.state.running());
    for (const std::uint16_t value :
         {dsp::test::kSilentLow, dsp::test::kSilentHigh,
          dsp::test::kStoppedCore}) {
        bench.serveCoreStatus(value);
        EXPECT_FALSE(bench.state.running()) << value;
    }
}

/// A core that cannot be read is not running.
// uses-cert: stamp GOLD F3C6-18CF-A9A1-F8E3
TEST(DspRunState, BusFailureIsNotRunning)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kCoreRunning);
    bench.bus.failOnCall(dsp::test::kFirstCall);
    EXPECT_FALSE(bench.state.running());
}
