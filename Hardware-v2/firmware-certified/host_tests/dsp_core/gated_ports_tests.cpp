// uses-cert: stamp-file GOLD 584C-FF7B-B28B-FB6A
/// @file
/// Host tests of the bus and pins that refuse to drive an unpowered chip.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/gated_adau_bus.hpp"
#include "dsp/gated_dsp_pins.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

using dsp::DspError;

/// Both gates over fakes that record every call.
// uses-cert: stamp GOLD 983C-5FC0-80F7-F2CD
struct Bench {
    dsp::fakes::CallLog log;
    dsp::fakes::FakeAdauBus chip{log};
    dsp::fakes::FakeDspPins lines{log};
    dsp::fakes::FakeAnalogPower power;
    dsp::GatedAdauBus bus{chip, power};
    dsp::GatedDspPins pins{lines, power};
    std::vector<std::uint8_t> data{dsp::test::kDistinctValueHigh};
};

}  // namespace

/// With the supply on both gates only forward.
// uses-cert: stamp GOLD 54A8-1370-867F-2321
TEST(GatedPorts, ForwardWithTheSupplyOn)
{
    Bench bench;
    EXPECT_TRUE(bench.bus.write(dsp::test::kDistinctAddress, bench.data));
    EXPECT_TRUE(bench.bus.read(dsp::test::kDistinctAddress, bench.data));
    EXPECT_TRUE(bench.pins.holdSelfBootLow());
    EXPECT_TRUE(bench.pins.holdReset());
    EXPECT_TRUE(bench.pins.releaseReset());
    EXPECT_EQ(bench.log,
              (dsp::fakes::CallLog{"bus.write", "bus.read",
                                   "pins.holdSelfBootLow", "pins.holdReset",
                                   "pins.releaseReset"}));
}

/// With the supply off nothing is transferred and no level is driven.
// uses-cert: stamp GOLD D892-2146-AE9C-1A64
TEST(GatedPorts, RefuseWithTheSupplyOff)
{
    Bench bench;
    bench.power.switchOff();
    EXPECT_EQ(bench.bus.write(dsp::test::kDistinctAddress, bench.data)
                  .error(),
              DspError::NotPowered);
    EXPECT_EQ(bench.bus.read(dsp::test::kDistinctAddress, bench.data).error(),
              DspError::NotPowered);
    EXPECT_EQ(bench.pins.holdSelfBootLow().error(), DspError::NotPowered);
    EXPECT_EQ(bench.pins.holdReset().error(), DspError::NotPowered);
    EXPECT_EQ(bench.pins.releaseReset().error(), DspError::NotPowered);
    EXPECT_TRUE(bench.log.empty());
}

/// Letting go of a line is always possible.
// uses-cert: stamp GOLD 6203-713D-046A-C031
TEST(GatedPorts, AlwaysReleaseThePins)
{
    Bench bench;
    bench.power.switchOff();
    EXPECT_TRUE(bench.pins.releaseSelfBoot());
    EXPECT_TRUE(bench.pins.releaseAll());
    EXPECT_EQ(bench.log, (dsp::fakes::CallLog{"pins.releaseSelfBoot",
                                              "pins.releaseAll"}));
}
