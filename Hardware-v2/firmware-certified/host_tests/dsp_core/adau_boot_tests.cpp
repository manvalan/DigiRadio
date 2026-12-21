// uses-cert: stamp-file GOLD AD61-5D9D-9DDE-8DA8
/// @file
/// Host tests of the sequence that puts the ADAU1452 slave port in SPI mode.

#include <cstddef>
#include <string>

#include <gtest/gtest.h>

#include "dsp/adau_boot.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

/// The boot sequence wired to fakes that share one log.
// uses-cert: stamp GOLD 0FFA-3A34-B8AA-E67A
struct Bench {
    dsp::fakes::CallLog log;
    dsp::fakes::FakeDspPins pins{log};
    dsp::fakes::FakeDelay delay{log};
    dsp::fakes::FakeAnalogPower power;
    dsp::fakes::FakeAdauBus bus{log};
    dsp::AdauRegisters registers{bus};
    dsp::AdauBoot boot{registers, {pins, delay, power}};
};

/// Log entry of a wait of the given length.
// uses-cert: stamp GOLD 7702-982D-B018-F1A9
std::string waitOf(std::uint32_t milliseconds)
{
    return "delay.wait " + std::to_string(milliseconds);
}

/// The whole log of a successful sequence.
// uses-cert: stamp GOLD 098F-D640-BBB4-4D84
dsp::fakes::CallLog fullSequence()
{
    return {"pins.holdSelfBootLow", "pins.holdReset",
            waitOf(dsp::test::kResetLowWaitMs), "pins.releaseReset",
            waitOf(dsp::test::kLockWaitMs), "pins.releaseSelfBoot", "bus.write",
            "bus.write", "bus.write"};
}

/// The log of a sequence that stopped after the given number of entries.
// uses-cert: stamp GOLD 65B1-4008-C30A-7234
dsp::fakes::CallLog sequenceUpTo(const std::string& last)
{
    dsp::fakes::CallLog expected;
    for (const auto& entry : fullSequence()) {
        expected.push_back(entry);
        if (entry == last) {
            break;
        }
    }
    return expected;
}

}  // namespace

/// Pins, waits and toggle writes happen in the data-sheet order, and so no
/// write reaches the bus before the reset is released.
// uses-cert: stamp GOLD 44B3-413A-F6B8-C64A
TEST(AdauBoot, RunsTheStepsInOrder)
{
    Bench bench;
    ASSERT_TRUE(bench.boot.enterSpiMode().has_value());
    EXPECT_EQ(bench.log, fullSequence());
}

/// The three dummy writes put 0x0000 into PLL_CTRL0.
// uses-cert: stamp GOLD 39BD-5408-9367-5CBA
TEST(AdauBoot, TogglesWithZeroWritesToPllControl)
{
    Bench bench;
    ASSERT_TRUE(bench.boot.enterSpiMode().has_value());
    ASSERT_EQ(bench.bus.writes().size(), dsp::test::kToggleWrites);
    for (const auto& write : bench.bus.writes()) {
        EXPECT_EQ(write.address, dsp::test::kPllCtrl0Address);
        EXPECT_EQ(write.data, (std::vector<std::uint8_t>{0, 0}));
    }
}

/// With the analog supply off nothing is touched.
// uses-cert: stamp GOLD 6677-1BB6-9AEE-899D
TEST(AdauBoot, RefusesWithoutAnalogSupply)
{
    Bench bench;
    bench.power.switchOff();
    const auto result = bench.boot.enterSpiMode();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), dsp::DspError::NotPowered);
    EXPECT_TRUE(bench.log.empty());
}

/// A pin failure at any step stops everything after it.
// uses-cert: stamp GOLD DF18-6C5E-4260-A445
TEST(AdauBoot, PinFailureStopsTheSequence)
{
    for (const char* action :
         {"pins.holdSelfBootLow", "pins.holdReset", "pins.releaseReset",
          "pins.releaseSelfBoot"}) {
        Bench bench;
        bench.pins.failOn(action);
        const auto result = bench.boot.enterSpiMode();
        ASSERT_FALSE(result.has_value()) << action;
        EXPECT_EQ(result.error(), dsp::DspError::Spi) << action;
        EXPECT_EQ(bench.log, sequenceUpTo(action)) << action;
    }
}

/// A bus failure on any toggle write is returned and ends the writes.
// uses-cert: stamp GOLD F6A4-4C93-1B2C-8CAC
TEST(AdauBoot, BusFailureStopsTheToggles)
{
    for (const std::size_t call :
         {dsp::test::kFirstCall, dsp::test::kSecondCall,
          dsp::test::kThirdCall}) {
        Bench bench;
        bench.bus.failOnCall(call);
        const auto result = bench.boot.enterSpiMode();
        ASSERT_FALSE(result.has_value()) << call;
        EXPECT_EQ(result.error(), dsp::DspError::Spi) << call;
        EXPECT_EQ(bench.bus.writes().size(), call);
    }
}
