// uses-cert: stamp-file GOLD ECEC-70D5-EF84-6866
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
// uses-cert: stamp GOLD F992-A56D-C4B8-3E4A
struct Bench {
    dsp::fakes::CallLog log;
    dsp::fakes::FakeAdauBus bus{log};
    dsp::AdauRegisters registers{bus};
    dsp::CoreProbe probe{registers};

    /// Makes the core status register read the given value.
    // uses-cert: stamp GOLD F5D9-E22C-BF7A-6DCB
    void serveCoreStatus(std::uint16_t value)
    {
        bus.serve(dsp::kRegCoreStatus,
                  {static_cast<std::uint8_t>(value >> dsp::kByteBits),
                   static_cast<std::uint8_t>(value & dsp::kByteMask)});
    }
};

}  // namespace

/// A register write sends the high byte first.
// uses-cert: stamp GOLD 1CCC-106D-7728-7B3E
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
// uses-cert: stamp GOLD 57BC-53E7-ADAA-A9A1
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
// uses-cert: stamp GOLD 4DB2-42FF-31DA-74DE
TEST(AdauRegisters, ReadDoesNotFilterSilentValues)
{
    Bench bench;
    const auto read = bench.registers.read16(dsp::test::kDistinctAddress);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(*read, dsp::test::kSilentLow);
}

/// Bus failures keep their cause, in both directions.
// uses-cert: stamp GOLD 6F86-248F-1F10-CA06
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
// uses-cert: stamp GOLD 6C6D-8128-0BE3-7428
TEST(CoreProbe, GivesTheWordOfARunningCore)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kCoreRunning);
    EXPECT_EQ(bench.probe.check(),
              dsp::CoreStatusWord{dsp::test::kCoreRunning});
}

/// A sleeping core runs, and the probe gives the word the chip gave.
// uses-cert: stamp GOLD AE4D-E7EB-5B3E-990A
TEST(CoreProbe, GivesTheWordOfASleepingCore)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kSleepingCore);
    EXPECT_EQ(bench.probe.check(),
              dsp::CoreStatusWord{dsp::test::kSleepingCore});
}

/// A silent chip and a stopped core keep their own cause.
// uses-cert: stamp GOLD 17FA-0E04-BF3A-A789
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
// uses-cert: stamp GOLD 50E1-5D4F-A578-6DCA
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
// uses-cert: stamp GOLD CD9A-595B-A6C9-C6F9
TEST(CoreProbe, PassesOnABusFailure)
{
    Bench bench;
    bench.serveCoreStatus(dsp::test::kCoreRunning);
    bench.bus.failOnCall(dsp::test::kFirstCall);
    EXPECT_EQ(bench.probe.check().error(), dsp::DspError::Spi);
}
