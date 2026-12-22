// uses-cert: stamp-file GOLD 0653-444E-56C0-9B95
/// @file
/// Host tests of the bytes of the DAB commands.

#include <algorithm>

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_command.hpp"

namespace {

using radio::DabChannel;

// uses-cert: stamp GOLD 04A1-9042-202D-8A2B
TEST(DabCommand, tunesAChannelByItsIndex)
{
    const auto channel = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(channel.has_value());
    EXPECT_TRUE(std::ranges::equal(radio::dabTuneFreq(*channel).bytes(),
                                   radio_test::kTuneLastBytes));
}

/// A forced capacitor travels in the ANTCAP bytes.
// uses-cert: stamp GOLD 26C0-1CA2-49D0-F379
TEST(DabCommand, tunesWithAnAntennaCapacitor)
{
    const auto channel = DabChannel::fromIndex(radio_test::kLastIndex);
    const auto capacitor =
        radio::AntennaCapacitor::make(radio_test::kDabForcedAntCap);
    ASSERT_TRUE(channel.has_value() && capacitor.has_value());
    EXPECT_TRUE(
        std::ranges::equal(radio::dabTuneFreq(*channel, *capacitor).bytes(),
                           radio_test::kTuneLastForcedBytes));
}

// uses-cert: stamp GOLD 4342-2C34-7052-8DDF
TEST(DabCommand, asksTheDigradStatus)
{
    EXPECT_TRUE(std::ranges::equal(
        radio::dabDigradStatus(radio::StcAck::Acknowledge).bytes(),
        radio_test::kDigradAckBytes));
    EXPECT_TRUE(std::ranges::equal(
        radio::dabDigradStatus(radio::StcAck::Keep).bytes(),
        radio_test::kDigradKeepBytes));
}

// uses-cert: stamp GOLD 67BC-9007-8931-208F
TEST(DabCommand, asksTheServiceList)
{
    EXPECT_TRUE(std::ranges::equal(radio::getDigitalServiceList().bytes(),
                                   radio_test::kServiceListBytes));
}

// uses-cert: stamp GOLD 0B36-E03A-BE5E-3525
TEST(DabCommand, startsAndStopsAService)
{
    const radio::DabServiceRef service{radio_test::kServiceId,
                                       radio_test::kComponentId};
    EXPECT_TRUE(std::ranges::equal(radio::startDigitalService(service).bytes(),
                                   radio_test::kStartBytes));
    EXPECT_TRUE(std::ranges::equal(radio::stopDigitalService(service).bytes(),
                                   radio_test::kStopBytes));
}

// uses-cert: stamp GOLD 2245-BB02-A915-9FC8
TEST(DabCommand, installsTheWholeBandPlan)
{
    const auto command = radio::dabSetFreqList();
    const std::span<const std::uint8_t> bytes(command);
    ASSERT_EQ(bytes.size(), radio_test::kFreqListSize);
    EXPECT_TRUE(std::ranges::equal(
        bytes.first(radio_test::kFreqListStart.size()),
        radio_test::kFreqListStart));
    EXPECT_TRUE(std::ranges::equal(
        bytes.last(radio_test::kFreqListEnd.size()),
        radio_test::kFreqListEnd));
}

}  // namespace
