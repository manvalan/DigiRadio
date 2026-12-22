// uses-cert: stamp-file GOLD 1FB9-6BAF-0C6D-B6B2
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

// uses-cert: stamp GOLD E6A1-8CE0-F43A-EA31
dsp::PhaseSpread spreadOf(std::uint8_t reads)
{
    return {core::fromChrono<core::us>(kStep), *MeterReads::make(reads)};
}

// uses-cert: stamp GOLD FFBE-2A24-82B9-BE7A
class LevelMeterTest : public ::testing::Test {
protected:
    dsp::fakes::MeterBus bus_;
    dsp::fakes::MeterDelay delay_;
    dsp::LevelMeter meter_{bus_, delay_};
};

// uses-cert: stamp GOLD C74C-A132-3908-6DEF
TEST_F(LevelMeterTest, TakesTheMiddleOfAnOddNumberOfReads)
{
    bus_.words.assign(std::begin(kUnsortedWords), std::end(kUnsortedWords));
    const auto read = meter_.read(MeterId::RadioLeft, spreadOf(kThreeReads));
    ASSERT_TRUE(read);
    EXPECT_EQ(*read, kHalfScaleLevel);
}

// uses-cert: stamp GOLD 9642-3921-6638-ED61
TEST_F(LevelMeterTest, AveragesTheTwoMiddleReadsOfAnEvenNumber)
{
    bus_.words.assign(std::begin(kEvenWords), std::end(kEvenWords));
    const auto read = meter_.read(MeterId::RadioLeft, spreadOf(kTenReads));
    ASSERT_TRUE(read);
    EXPECT_EQ(*read, kEvenMedian);
}

// uses-cert: stamp GOLD 6DF2-DCDD-9512-3CFD
TEST_F(LevelMeterTest, ReadsOneCellAsOftenAsAskedAndWaitsBetween)
{
    ASSERT_TRUE(meter_.read(MeterId::OutLineRight, spreadOf(kTenReads)));
    ASSERT_EQ(bus_.addresses.size(), kTenReads);
    const auto cell = dsp::addressOf(meterCell(MeterId::OutLineRight));
    EXPECT_EQ(std::ranges::count(bus_.addresses, cell), kTenReads);
    ASSERT_EQ(delay_.waits.size(), kTenReads - 1);
    EXPECT_EQ(delay_.waits.front(), core::fromChrono<core::us>(kStep));
}

// uses-cert: stamp GOLD 2744-9B61-305F-D069
TEST_F(LevelMeterTest, ABusErrorIsPassedOn)
{
    bus_.broken = true;
    const auto read = meter_.read(MeterId::RadioLeft, spreadOf(kTenReads));
    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), dsp::DspError::Spi);
}

// uses-cert: stamp GOLD CEF7-19B3-7978-87E1
TEST(MeterReadsTest, IsBounded)
{
    EXPECT_FALSE(MeterReads::make(0));
    EXPECT_FALSE(MeterReads::make(kTooManyReads));
}

}  // namespace
