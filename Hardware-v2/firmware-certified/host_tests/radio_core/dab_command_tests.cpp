// uses-cert: stamp-file GOLD 9BA5-7930-FB7E-0DC0
/// @file
/// Host tests of the bytes of the DAB commands.

#include <algorithm>

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_command.hpp"

namespace {

using radio::DabChannel;

// uses-cert: stamp GOLD 78B5-285B-6AE6-F2CE
TEST(DabCommand, tunesAChannelByItsIndex)
{
    const auto channel = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(channel.has_value());
    EXPECT_TRUE(std::ranges::equal(radio::dabTuneFreq(*channel).bytes(),
                                   radio_test::kTuneLastBytes));
}

/// A forced capacitor travels in the ANTCAP bytes.
// uses-cert: stamp GOLD AB25-7802-76BE-5329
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

// uses-cert: stamp GOLD AF26-2B2B-4F80-4F7E
TEST(DabCommand, asksTheDigradStatus)
{
    EXPECT_TRUE(std::ranges::equal(
        radio::dabDigradStatus(radio::StcAck::Acknowledge).bytes(),
        radio_test::kDigradAckBytes));
    EXPECT_TRUE(std::ranges::equal(
        radio::dabDigradStatus(radio::StcAck::Keep).bytes(),
        radio_test::kDigradKeepBytes));
}

// uses-cert: stamp GOLD 7D25-647B-DBFE-8640
TEST(DabCommand, asksTheServiceList)
{
    EXPECT_TRUE(std::ranges::equal(radio::getDigitalServiceList().bytes(),
                                   radio_test::kServiceListBytes));
}

// uses-cert: stamp GOLD 3DE9-1F4F-9972-F3F3
TEST(DabCommand, startsAndStopsAService)
{
    const radio::DabServiceRef service{radio_test::kServiceId,
                                       radio_test::kComponentId};
    EXPECT_TRUE(std::ranges::equal(radio::startDigitalService(service).bytes(),
                                   radio_test::kStartBytes));
    EXPECT_TRUE(std::ranges::equal(radio::stopDigitalService(service).bytes(),
                                   radio_test::kStopBytes));
}

// uses-cert: stamp GOLD 3AE7-110B-95E3-F240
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
