// uses-cert: stamp-file GOLD A0C2-B77E-B024-9334
/// @file
/// The periodic measure of all meters and bands.

#include <gtest/gtest.h>

#include <algorithm>

#include "dsp/adau_spi_device.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/meter_sweeper.hpp"
#include "fakes.hpp"
#include "meter_fakes.hpp"
#include "meter_sweep_test_constants.hpp"
#include "meter_test_constants.hpp"

namespace {

using namespace dsp::sweep_test;
using dsp::MeterId;
using dsp::meter_test::kFullScale;
using dsp::meter_test::kHalfScale;
using dsp::meter_test::kHalfScaleLevel;

/// The sweeper on a fake bus, with a demand and a clock.
// uses-cert: stamp GOLD 9782-FFB3-1DF4-0281
class MeterSweeperTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 5BD7-39A1-D8BE-04CA
    MeterSweeperTest() { bus_.steady = kHalfScale; }

    /// Someone asks now.
    // uses-cert: stamp GOLD 37E6-E713-C47D-FC13
    void ask() { demand_.note(clock_.now()); }

    /// Lets time pass, then steps.
    // uses-cert: stamp GOLD AB48-6662-3CCB-6109
    void stepAfter(std::chrono::milliseconds wait)
    {
        clock_.advance(wait);
        sweeper_.step();
    }

    dsp::fakes::MeterBus bus_;
    dsp::fakes::MeterDelay delay_;
    dsp::fakes::FakeDspClock clock_;
    dsp::MeterDemand demand_;
    dsp::MeterSweeper sweeper_{{bus_, delay_, clock_, demand_}};
};

// uses-cert: stamp GOLD 1D8D-A7CC-E53D-5178
TEST_F(MeterSweeperTest, WithoutDemandTheBusIsQuiet)
{
    stepAfter(dsp::kMeterSweepPeriod);
    EXPECT_TRUE(bus_.addresses.empty());
    EXPECT_FALSE(sweeper_.latest());
}

// uses-cert: stamp GOLD 9254-07BD-01AB-4B7D
TEST_F(MeterSweeperTest, MeasuresEveryMeterAndBand)
{
    bus_.words.assign(dsp::kSweepReads, kFullScale);
    clock_.advance(kAsked);
    ask();
    sweeper_.step();
    ASSERT_TRUE(sweeper_.latest());
    const dsp::MeterSweep& sweep = *sweeper_.latest();
    EXPECT_EQ(bus_.addresses.size(), kMeasured * dsp::kSweepReads);
    EXPECT_EQ(sweep.level(MeterId::RadioLeft).value(), 0);
    EXPECT_EQ(sweep.level(MeterId::OutLineRight), kHalfScaleLevel);
    EXPECT_EQ(sweep.bands.back(), kHalfScaleLevel);
    EXPECT_EQ(sweep.at, clock_.now());
}

// uses-cert: stamp GOLD C349-45E9-DF2F-F563
TEST_F(MeterSweeperTest, ReadsEveryCellOfTheExport)
{
    ask();
    sweeper_.step();
    for (const dsp::CellAddress band : dsp::kBandCells) {
        EXPECT_EQ(std::ranges::count(bus_.addresses, dsp::addressOf(band)),
                  dsp::kSweepReads);
    }
    const auto cell = dsp::addressOf(meterCell(MeterId::Esp32Left));
    EXPECT_EQ(std::ranges::count(bus_.addresses, cell), dsp::kSweepReads);
}

// uses-cert: stamp GOLD 6920-A352-2583-6AFF
TEST_F(MeterSweeperTest, MeasuresOncePerPeriod)
{
    ask();
    sweeper_.step();
    const auto reads = bus_.addresses.size();
    stepAfter(kNearlyAPeriod);
    EXPECT_EQ(bus_.addresses.size(), reads);
    stepAfter(kTick);
    EXPECT_EQ(bus_.addresses.size(), reads + reads);
}

// uses-cert: stamp GOLD 3068-91BE-7203-B251
TEST_F(MeterSweeperTest, StopsWhenNobodyAsksAnyMore)
{
    ask();
    sweeper_.step();
    const auto reads = bus_.addresses.size();
    stepAfter(dsp::kMeterDemandWindow);
    EXPECT_EQ(bus_.addresses.size(), reads);
}

// uses-cert: stamp GOLD 9CD7-5855-C610-A4E8
TEST_F(MeterSweeperTest, ABusErrorKeepsThePreviousSweepWhichAges)
{
    ask();
    sweeper_.step();
    const auto taken = sweeper_.latest()->at;
    bus_.broken = true;
    ask();
    stepAfter(dsp::kMeterSweepPeriod);
    ASSERT_TRUE(sweeper_.latest());
    EXPECT_EQ(sweeper_.latest()->at, taken);
}

// uses-cert: stamp GOLD 87FD-2F51-BC01-51FB
TEST_F(MeterSweeperTest, AHoldKeepsTheBusQuietForTheQuietTime)
{
    ask();
    sweeper_.hold();
    stepAfter(dsp::kMeterQuietAfterCommand - kTick);
    EXPECT_TRUE(bus_.addresses.empty());
    stepAfter(kTick);
    EXPECT_FALSE(bus_.addresses.empty());
}

// uses-cert: stamp GOLD 1A10-404B-9310-6CD8
TEST_F(MeterSweeperTest, ForgetDropsTheSweepAndHolds)
{
    ask();
    sweeper_.step();
    sweeper_.forget();
    EXPECT_FALSE(sweeper_.latest());
    const auto reads = bus_.addresses.size();
    stepAfter(dsp::kMeterSweepPeriod);
    EXPECT_EQ(bus_.addresses.size(), reads);
}

/// The waits, the bits at the SPI clock and an allowance for the driver stay
/// under half the period of the task.
// uses-cert: stamp GOLD 3F62-2533-BA59-7689
TEST_F(MeterSweeperTest, ASweepTakesLessThanHalfTheTaskPeriod)
{
    ask();
    sweeper_.step();
    double micros = 0;
    for (const auto wait : delay_.waits) {
        micros += wait.value();
    }
    const double transfer =
        kBitsPerRead * kMicrosPerSecond / dsp::kAdauSpiClock.value();
    micros += bus_.addresses.size() * (transfer + kDriverMicrosPerRead);
    const std::chrono::duration<double, std::micro> half =
        dsp::kDspServicePeriod / 2;
    EXPECT_LT(micros, half.count());
}

}  // namespace
