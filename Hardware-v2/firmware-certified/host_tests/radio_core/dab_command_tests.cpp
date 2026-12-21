// uses-cert: stamp-file GOLD 511A-9483-E447-B806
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

}  // namespace
