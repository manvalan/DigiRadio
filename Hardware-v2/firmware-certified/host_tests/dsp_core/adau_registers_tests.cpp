// uses-cert: stamp-file GOLD 0018-F9CA-0E03-B519
/// @file
/// Host tests of the 16-bit register access and of the core probe.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/adau_registers.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/core_probe.hpp"
#include "core_status_test_constants.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

/// Register access and core probe over a fake bus.
// uses-cert: stamp GOLD 5336-C2C7-A509-8F77
struct Bench {
    dsp::fakes::CallLog log;
    dsp::fakes::FakeAdauBus bus{log};
    dsp::AdauRegisters registers{bus};
    dsp::CoreProbe probe{registers};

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

/// The word of a running core comes back as read.
// uses-cert: stamp GOLD 8852-C624-0A57-1894
TEST(CoreProbe, GivesTheWordOfARunningCore)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kCoreRunning);
    EXPECT_EQ(bench.probe.check(),
              dsp::CoreStatusWord{dsp::test::kCoreRunning});
}

/// A sleeping core runs, and the probe gives the word the chip gave.
// uses-cert: stamp GOLD F041-C12F-BD56-86CA
TEST(CoreProbe, GivesTheWordOfASleepingCore)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kSleepingCore);
    EXPECT_EQ(bench.probe.check(),
              dsp::CoreStatusWord{dsp::test::kSleepingCore});
}

/// A silent chip and a stopped core keep their own cause.
// uses-cert: stamp GOLD B9C5-84AF-52A1-91D7
TEST(CoreProbe, TellsWhyTheCoreDoesNotRun)
{
    Bench bench;
    for (const std::uint16_t value :
         {dsp::test::kSilentLow, dsp::test::kSilentHigh}) {
        bench.serveCoreStatus(value);
        EXPECT_EQ(bench.probe.check().error(), dsp::DspError::Unhealthy)
            << value;
    }
    bench.serveCoreStatus(dsp::test::kStoppedCore);
    EXPECT_EQ(bench.probe.check().error(), dsp::DspError::CoreNotRunning);
}

/// The probe keeps the last word to be told, good or bad, and none for a
/// read that the bus failed.
// uses-cert: stamp GOLD 2564-8614-876E-BCC1
TEST(CoreProbe, TellsTheLastWordRead)
{
    Bench bench;
    EXPECT_FALSE(bench.probe.lastRead());
    bench.serveCoreStatus(dsp::test::kStoppedCore);
    EXPECT_FALSE(bench.probe.check());
    EXPECT_EQ(bench.probe.lastRead(),
              dsp::CoreStatusWord{dsp::test::kStoppedCore});
    bench.bus.failOnCall(dsp::test::kSecondCall);
    EXPECT_FALSE(bench.probe.check());
    EXPECT_FALSE(bench.probe.lastRead());
}

/// A core that cannot be read is not running.
// uses-cert: stamp GOLD 5578-BAF4-06F7-8F08
TEST(CoreProbe, PassesOnABusFailure)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kCoreRunning);
    bench.bus.failOnCall(dsp::test::kFirstCall);
    EXPECT_EQ(bench.probe.check().error(), dsp::DspError::Spi);
}
