// uses-cert: stamp-file GOLD 915D-0493-8750-09B1
/// @file
/// Contract tests of the tune, play and seek requests.

#include <gtest/gtest.h>

#include "api/tuner_codec.hpp"
#include "api_test_constants.hpp"

namespace {

using api::ApiError;

/// Why the tune request is refused.
// uses-cert: stamp GOLD 9F45-E42C-8244-A7DB
ApiError tuneError(const char *body)
{
    const auto request = api::parseTuneRequest(body);
    EXPECT_FALSE(request.has_value()) << body;
    return request.error_or(ApiError::TooLarge);
}

/// Why the play request is refused.
// uses-cert: stamp GOLD 7412-3513-5A12-D491
ApiError playError(const char *body)
{
    const auto request = api::parsePlayRequest(body);
    EXPECT_FALSE(request.has_value()) << body;
    return request.error_or(ApiError::TooLarge);
}

// uses-cert: stamp GOLD F009-E36C-55DD-82AF
TEST(TuneRequestCodec, ReadsTheLegacyDabBody)
{
    const auto request =
        api::parseTuneRequest(R"({"band":"dab","freq_index":12})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->band, api::TunerBand::Dab);
    EXPECT_EQ(request->freqIndex, api_test::kDabIndex);
    EXPECT_FALSE(request->antCap.has_value());
}

// uses-cert: stamp GOLD F938-57B7-7612-82A3
TEST(TuneRequestCodec, ReadsTheLegacyFmBody)
{
    const auto request =
        api::parseTuneRequest(R"({"band":"fm","frequency_khz":101500})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->band, api::TunerBand::Fm);
    EXPECT_EQ(request->frequencyKhz, api_test::kFmKhz);
}

// uses-cert: stamp GOLD E1F0-F291-E854-E2A8
TEST(TuneRequestCodec, AcceptsTheEndsOfTheRanges)
{
    const auto low = api::parseTuneRequest(
        R"({"band":"fm","frequency_khz":64000,"antcap":128})");
    ASSERT_TRUE(low.has_value());
    EXPECT_EQ(low->frequencyKhz, api_test::kLowestFmKhz);
    EXPECT_EQ(low->antCap, api_test::kHighestAntcap);
    const auto high =
        api::parseTuneRequest(R"({"band":"fm","frequency_khz":108000})");
    ASSERT_TRUE(high.has_value());
    EXPECT_EQ(high->frequencyKhz, api_test::kHighestFmKhz);
    const auto dab =
        api::parseTuneRequest(R"({"band":"dab","freq_index":37})");
    ASSERT_TRUE(dab.has_value());
    EXPECT_EQ(dab->freqIndex, api_test::kHighestDabIndex);
}

// uses-cert: stamp GOLD 9147-FF0A-9CEB-EC75
TEST(TuneRequestCodec, IgnoresAnUnusableAntcap)
{
    for (const char *body :
         {R"({"band":"dab","freq_index":1,"antcap":129})",
          R"({"band":"dab","freq_index":1,"antcap":-1})",
          R"({"band":"dab","freq_index":1,"antcap":"1"})"}) {
        const auto request = api::parseTuneRequest(body);
        ASSERT_TRUE(request.has_value()) << body;
        EXPECT_FALSE(request->antCap.has_value()) << body;
    }
}

// uses-cert: stamp GOLD B8CA-F57B-E3CC-EA7E
TEST(TuneRequestCodec, RefusesAFrequencyOutOfRange)
{
    EXPECT_EQ(tuneError(R"({"band":"fm","frequency_khz":50000})"),
              ApiError::OutOfRange);
    EXPECT_EQ(tuneError(R"({"band":"fm","frequency_khz":108001})"),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD F9C0-1DA0-44A1-0879
TEST(TuneRequestCodec, RefusesAnIndexOutOfRange)
{
    EXPECT_EQ(tuneError(R"({"band":"dab","freq_index":38})"),
              ApiError::OutOfRange);
    EXPECT_EQ(tuneError(R"({"band":"dab","freq_index":-1})"),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 627D-78E8-65F0-CD50
TEST(TuneRequestCodec, RefusesAMissingField)
{
    EXPECT_EQ(tuneError(R"({"frequency_khz":101500})"),
              ApiError::MissingField);
    EXPECT_EQ(tuneError(R"({"band":""})"), ApiError::MissingField);
    EXPECT_EQ(tuneError(R"({"band":"fm"})"), ApiError::MissingField);
    EXPECT_EQ(tuneError(R"({"band":"dab"})"), ApiError::MissingField);
}

// uses-cert: stamp GOLD 9950-E99C-6EF3-BB17
TEST(TuneRequestCodec, RefusesAWrongType)
{
    EXPECT_EQ(tuneError(R"({"band":1})"), ApiError::WrongType);
    EXPECT_EQ(tuneError(R"({"band":"fm","frequency_khz":"101500"})"),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD 7AE1-1511-46FF-F4B3
TEST(TuneRequestCodec, RefusesAnUnknownBandAndBrokenJson)
{
    EXPECT_EQ(tuneError(R"({"band":"am"})"), ApiError::InvalidJson);
    EXPECT_EQ(tuneError("not json"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 2899-76E4-940F-884A
TEST(PlayRequestCodec, ReadsTheLegacyBody)
{
    const auto request =
        api::parsePlayRequest(R"({"service_id":42,"component_id":7})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->serviceId, api_test::kServiceId);
    EXPECT_EQ(request->componentId, api_test::kComponentId);
}

// uses-cert: stamp GOLD 09EB-4ABA-3BBB-253B
TEST(PlayRequestCodec, AcceptsTheLargestIdentifier)
{
    const auto request = api::parsePlayRequest(
        R"({"service_id":4294967295,"component_id":0})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->serviceId, api_test::kLargestId);
}

// uses-cert: stamp GOLD 2B8B-53AE-2ACB-8AAA
TEST(PlayRequestCodec, RefusesAMissingField)
{
    EXPECT_EQ(playError(R"({"component_id":7})"), ApiError::MissingField);
    EXPECT_EQ(playError(R"({"service_id":42})"), ApiError::MissingField);
}

// uses-cert: stamp GOLD 8BEE-FFBB-E4B1-C470
TEST(PlayRequestCodec, RefusesAnIdentifierOutOfRange)
{
    EXPECT_EQ(playError(R"({"service_id":4294967296,"component_id":7})"),
              ApiError::OutOfRange);
    EXPECT_EQ(playError(R"({"service_id":42,"component_id":-1})"),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 52A4-DEC6-B7FC-6FFC
TEST(PlayRequestCodec, RefusesBrokenJson)
{
    EXPECT_EQ(playError(""), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 6C02-256E-24A5-8D38
TEST(SeekRequestCodec, ReadsBothDirections)
{
    EXPECT_EQ(api::parseSeekRequest(R"({"direction":"up"})"),
              api::SeekDirection::Up);
    EXPECT_EQ(api::parseSeekRequest(R"({"direction":"down"})"),
              api::SeekDirection::Down);
}

// uses-cert: stamp GOLD 2CE6-19FC-14E9-9946
TEST(SeekRequestCodec, GoesUpWhenNothingIsAsked)
{
    for (const char *body :
         {"", "down", "{}", R"({"direction":""})", R"({"direction":1})"}) {
        EXPECT_EQ(api::parseSeekRequest(body), api::SeekDirection::Up)
            << body;
    }
}

// uses-cert: stamp GOLD 7CA8-5CD9-F7B9-7173
TEST(SeekRequestCodec, RefusesAnotherDirection)
{
    const auto request =
        api::parseSeekRequest(R"({"direction":"sideways"})");
    ASSERT_FALSE(request.has_value());
    EXPECT_EQ(request.error(), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 6A76-F32F-639C-CD82
TEST(SeekRequestCodec, RefusesBrokenJson)
{
    const auto request = api::parseSeekRequest(R"({"direction":)");
    ASSERT_FALSE(request.has_value());
    EXPECT_EQ(request.error(), ApiError::InvalidJson);
}

}  // namespace
