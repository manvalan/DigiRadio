// uses-cert: stamp-file GOLD 9334-414F-B2E4-37D4
/// @file
/// Host tests of the alternative frequencies.

#include <gtest/gtest.h>

#include "radio/af_collector.hpp"
#include "rds_frames.hpp"

namespace {

/// Gives the collector a 0A group with these codes.
// uses-cert: stamp GOLD 3E39-F735-0F3D-41A1
void feed(radio::AfCollector& af, std::uint16_t codes,
          std::uint8_t errors = 0, std::uint16_t blockB = radio_test::kType0A)
{
    af.apply(radio_test::groupOf(
        {{radio_test::kPi, blockB, codes, 0}, errors}));
}

/// A frequency in kHz.
// uses-cert: stamp GOLD AE13-341A-C4E2-D9EF
core::Frequency<core::kHz> khz(std::int32_t value)
{
    return core::Frequency<core::kHz>{value};
}

}  // namespace

/// Two codes per group, once each.
// uses-cert: stamp GOLD CFB4-7618-CED6-15F0
TEST(AfCollector, KeepsEachFrequencyOnce)
{
    radio::AfCollector af;
    feed(af, radio_test::kTwoCodes);
    feed(af, radio_test::kTwoCodes);
    ASSERT_EQ(af.list().size(), 2);
    EXPECT_EQ(af.list().at(0), khz(radio_test::kKhz178));
    EXPECT_EQ(af.list().at(1), khz(radio_test::kKhz152));
}

/// 1 and 204 are the ends of the band.
// uses-cert: stamp GOLD 007F-BEA2-FDAA-8E1A
TEST(AfCollector, BandEnds)
{
    radio::AfCollector af;
    feed(af, radio_test::kEndCodes);
    ASSERT_EQ(af.list().size(), 2);
    EXPECT_EQ(af.list().at(0), khz(radio_test::kKhzFirst));
    EXPECT_EQ(af.list().at(1), khz(radio_test::kKhzLast));
}

/// Fillers, markers and LF/MF codes are no FM frequency.
// uses-cert: stamp GOLD 727C-4502-E27D-39A3
TEST(AfCollector, IgnoresOtherCodes)
{
    radio::AfCollector af;
    feed(af, radio_test::kFillerCodes);
    feed(af, radio_test::kUnusedCodes);
    feed(af, radio_test::kLowBandCodes);
    EXPECT_EQ(af.list().size(), 0);
}

/// Only clean 0A groups: 0B repeats the PI in block C.
// uses-cert: stamp GOLD 5129-9CA3-6B0E-2531
TEST(AfCollector, OnlyCleanVersionA)
{
    radio::AfCollector af;
    feed(af, radio_test::kTwoCodes, radio_test::kBleCCorrected);
    feed(af, radio_test::kTwoCodes, radio_test::kBleBCorrected);
    feed(af, radio_test::kTwoCodes, 0, radio_test::kType0B);
    EXPECT_EQ(af.list().size(), 0);
}

/// The list stops at 25; reset() empties it.
// uses-cert: stamp GOLD 9F8C-EAAB-0E95-6615
TEST(AfCollector, HoldsTwentyFive)
{
    radio::AfCollector af;
    std::uint16_t codes = radio_test::kFirstPair;
    for (std::size_t i = 0; i < radio_test::kPairsBeyondList; ++i) {
        feed(af, codes);
        codes += radio_test::kPairStep;
    }
    EXPECT_EQ(af.list().size(), radio::kAfCapacity);
    af.reset();
    EXPECT_EQ(af.list(), radio::AfList{});
}
