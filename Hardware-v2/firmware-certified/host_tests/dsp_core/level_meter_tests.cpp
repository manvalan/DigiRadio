// uses-cert: stamp-file GOLD AA2E-6DF9-A692-F0E0
/// @file
/// A meter read several times across a period, and its median.

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>

#include "core/quantity.hpp"
#include "dsp/level_meter.hpp"
#include "meter_fakes.hpp"
#include "meter_test_constants.hpp"

namespace {

using dsp::MeterId;
using dsp::MeterReads;
using namespace dsp::meter_test;

// uses-cert: stamp GOLD CA3D-0887-8981-FB1E
dsp::PhaseSpread spreadOf(std::uint8_t reads)
{
    return {core::fromChrono<core::us>(kStep), *MeterReads::make(reads)};
}

// uses-cert: stamp GOLD 8BC2-4469-562B-EB9F
class LevelMeterTest : public ::testing::Test {
protected:
    dsp::fakes::MeterBus bus_;
    dsp::fakes::MeterDelay delay_;
    dsp::LevelMeter meter_{bus_, delay_};
};

// uses-cert: stamp GOLD 0610-D799-6E17-0824
TEST_F(LevelMeterTest, TakesTheMiddleOfAnOddNumberOfReads)
{
    bus_.words.assign(std::begin(kUnsortedWords), std::end(kUnsortedWords));
    const auto read = meter_.read(MeterId::RadioLeft, spreadOf(kThreeReads));
    ASSERT_TRUE(read);
    EXPECT_EQ(*read, kHalfScaleLevel);
}

// uses-cert: stamp GOLD DFE5-7791-50BC-D01A
TEST_F(LevelMeterTest, AveragesTheTwoMiddleReadsOfAnEvenNumber)
{
    bus_.words.assign(std::begin(kEvenWords), std::end(kEvenWords));
    const auto read = meter_.read(MeterId::RadioLeft, spreadOf(kTenReads));
    ASSERT_TRUE(read);
    EXPECT_EQ(*read, kEvenMedian);
}

// uses-cert: stamp GOLD 6D32-2333-8899-F6FF
TEST_F(LevelMeterTest, ReadsOneCellAsOftenAsAskedAndWaitsBetween)
{
    ASSERT_TRUE(meter_.read(MeterId::OutLineRight, spreadOf(kTenReads)));
    ASSERT_EQ(bus_.addresses.size(), kTenReads);
    const auto cell = dsp::addressOf(meterCell(MeterId::OutLineRight));
    EXPECT_EQ(std::ranges::count(bus_.addresses, cell), kTenReads);
    ASSERT_EQ(delay_.waits.size(), kTenReads - 1);
    EXPECT_EQ(delay_.waits.front(), core::fromChrono<core::us>(kStep));
}

// uses-cert: stamp GOLD 6637-B9D0-96EE-0B9D
TEST_F(LevelMeterTest, ABusErrorIsPassedOn)
{
    bus_.broken = true;
    const auto read = meter_.read(MeterId::RadioLeft, spreadOf(kTenReads));
    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), dsp::DspError::Spi);
}

// uses-cert: stamp GOLD 0E9B-FFD0-65E0-39BC
TEST(MeterReadsTest, IsBounded)
{
    EXPECT_FALSE(MeterReads::make(0));
    EXPECT_FALSE(MeterReads::make(kTooManyReads));
}

}  // namespace
