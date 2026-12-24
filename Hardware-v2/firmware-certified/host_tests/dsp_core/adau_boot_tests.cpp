// uses-cert: stamp-file GOLD 2CF9-C73A-F117-A608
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
// uses-cert: stamp GOLD 8525-9D43-4520-461C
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
// uses-cert: stamp GOLD 0359-E626-3B38-CBA1
std::string waitOf(std::uint32_t milliseconds)
{
    return "delay.wait " + std::to_string(milliseconds);
}

/// The whole log of a successful sequence.
// uses-cert: stamp GOLD CD52-8C36-C63B-FF30
dsp::fakes::CallLog fullSequence()
{
    return {"pins.holdSelfBootLow", "pins.holdReset",
            waitOf(dsp::test::kResetLowWaitMs), "pins.releaseReset",
            waitOf(dsp::test::kLockWaitMs), "pins.releaseSelfBoot", "bus.write",
            "bus.write", "bus.write"};
}

/// The log of a sequence that stopped after the given number of entries.
// uses-cert: stamp GOLD E741-94C3-ED97-3373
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
// uses-cert: stamp GOLD 2BE3-4C04-1020-785D
TEST(AdauBoot, RunsTheStepsInOrder)
{
    Bench bench;
    ASSERT_TRUE(bench.boot.enterSpiMode().has_value());
    EXPECT_EQ(bench.log, fullSequence());
}

/// The three dummy writes put 0x0000 into PLL_CTRL0.
// uses-cert: stamp GOLD 2A02-7ACE-EA79-961C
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
// uses-cert: stamp GOLD 0893-D96A-7D8D-24E3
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
// uses-cert: stamp GOLD DAB9-8984-ED8A-76CD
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
// uses-cert: stamp GOLD 50AA-3280-4E63-9038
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
