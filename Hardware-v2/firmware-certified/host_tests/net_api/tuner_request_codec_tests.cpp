// uses-cert: stamp-file GOLD 19AA-5D7B-0CCC-532D
/// @file
/// Contract tests of the tune, play and seek requests.

#include <gtest/gtest.h>

#include "api/tuner_codec.hpp"
#include "api_test_constants.hpp"

namespace {

using api::ApiError;

/// Why the tune request is refused.
// uses-cert: stamp GOLD 2A5C-1892-CD8A-7FE6
ApiError tuneError(const char *body)
{
    const auto request = api::parseTuneRequest(body);
    EXPECT_FALSE(request.has_value()) << body;
    return request.error_or(ApiError::TooLarge);
}

/// Why the play request is refused.
// uses-cert: stamp GOLD 7A1C-135E-9903-C19D
ApiError playError(const char *body)
{
    const auto request = api::parsePlayRequest(body);
    EXPECT_FALSE(request.has_value()) << body;
    return request.error_or(ApiError::TooLarge);
}

// uses-cert: stamp GOLD 6DD7-ADD2-F7B6-6036
TEST(TuneRequestCodec, ReadsTheLegacyDabBody)
{
    const auto request =
        api::parseTuneRequest(R"({"band":"dab","freq_index":12})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->band, api::TunerBand::Dab);
    EXPECT_EQ(request->freqIndex, api_test::kDabIndex);
    EXPECT_EQ(request->antenna, api::AntennaChoice::automatic());
}

// uses-cert: stamp GOLD 29CE-C106-2F75-1E84
TEST(TuneRequestCodec, ReadsTheLegacyFmBody)
{
    const auto request =
        api::parseTuneRequest(R"({"band":"fm","frequency_khz":101500})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->band, api::TunerBand::Fm);
    EXPECT_EQ(request->frequencyKhz, api_test::kFmKhz);
}

// uses-cert: stamp GOLD 6D36-60D8-FD5E-16AC
TEST(TuneRequestCodec, AcceptsTheEndsOfTheRanges)
{
    const auto low = api::parseTuneRequest(
        R"({"band":"fm","frequency_khz":64000,"antcap":128})");
    ASSERT_TRUE(low.has_value());
    EXPECT_EQ(low->frequencyKhz, api_test::kLowestFmKhz);
    EXPECT_EQ(low->antenna,
              api::AntennaChoice::fixed(api_test::kHighestAntcap));
    const auto high =
        api::parseTuneRequest(R"({"band":"fm","frequency_khz":108000})");
    ASSERT_TRUE(high.has_value());
    EXPECT_EQ(high->frequencyKhz, api_test::kHighestFmKhz);
    const auto dab =
        api::parseTuneRequest(R"({"band":"dab","freq_index":37})");
    ASSERT_TRUE(dab.has_value());
    EXPECT_EQ(dab->freqIndex, api_test::kHighestDabIndex);
}

// uses-cert: stamp GOLD 0D32-502B-D2D8-3FF1
TEST(TuneRequestCodec, IgnoresAnUnusableAntcap)
{
    for (const char *body :
         {R"({"band":"dab","freq_index":1,"antcap":129})",
          R"({"band":"dab","freq_index":1,"antcap":-1})",
          R"({"band":"dab","freq_index":1,"antcap":"1"})"}) {
        const auto request = api::parseTuneRequest(body);
        ASSERT_TRUE(request.has_value()) << body;
        EXPECT_EQ(request->antenna, api::AntennaChoice::automatic())
            << body;
    }
}

/// R1: "saved" asks for the capacitor saved for the band.
// uses-cert: stamp GOLD DEFF-2B5E-D3EA-D204
TEST(TuneRequestCodec, ReadsTheSavedAntcap)
{
    const auto request = api::parseTuneRequest(
        R"({"band":"fm","frequency_khz":101500,"antcap":"saved"})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->antenna, api::AntennaChoice::saved());
}

// uses-cert: stamp GOLD 71E4-B822-791E-FD7C
TEST(TuneRequestCodec, RefusesAFrequencyOutOfRange)
{
    EXPECT_EQ(tuneError(R"({"band":"fm","frequency_khz":50000})"),
              ApiError::OutOfRange);
    EXPECT_EQ(tuneError(R"({"band":"fm","frequency_khz":108001})"),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 45B4-9960-1F37-4CFE
TEST(TuneRequestCodec, RefusesAnIndexOutOfRange)
{
    EXPECT_EQ(tuneError(R"({"band":"dab","freq_index":38})"),
              ApiError::OutOfRange);
    EXPECT_EQ(tuneError(R"({"band":"dab","freq_index":-1})"),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD C233-02E7-3A1C-38C6
TEST(TuneRequestCodec, RefusesAMissingField)
{
    EXPECT_EQ(tuneError(R"({"frequency_khz":101500})"),
              ApiError::MissingField);
    EXPECT_EQ(tuneError(R"({"band":""})"), ApiError::MissingField);
    EXPECT_EQ(tuneError(R"({"band":"fm"})"), ApiError::MissingField);
    EXPECT_EQ(tuneError(R"({"band":"dab"})"), ApiError::MissingField);
}

// uses-cert: stamp GOLD 955C-2941-54AA-512E
TEST(TuneRequestCodec, RefusesAWrongType)
{
    EXPECT_EQ(tuneError(R"({"band":1})"), ApiError::WrongType);
    EXPECT_EQ(tuneError(R"({"band":"fm","frequency_khz":"101500"})"),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD 8803-7975-1BA6-F6F6
TEST(TuneRequestCodec, RefusesAnUnknownBandAndBrokenJson)
{
    EXPECT_EQ(tuneError(R"({"band":"am"})"), ApiError::InvalidJson);
    EXPECT_EQ(tuneError("not json"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD ED6D-9552-BE6D-BBCA
TEST(PlayRequestCodec, ReadsTheLegacyBody)
{
    const auto request =
        api::parsePlayRequest(R"({"service_id":42,"component_id":7})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->serviceId, api_test::kServiceId);
    EXPECT_EQ(request->componentId, api_test::kComponentId);
}

// uses-cert: stamp GOLD 5EA4-9BE0-2218-59B3
TEST(PlayRequestCodec, AcceptsTheLargestIdentifier)
{
    const auto request = api::parsePlayRequest(
        R"({"service_id":4294967295,"component_id":0})");
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->serviceId, api_test::kLargestId);
}

// uses-cert: stamp GOLD 0711-50DB-EBE3-BB7C
TEST(PlayRequestCodec, RefusesAMissingField)
{
    EXPECT_EQ(playError(R"({"component_id":7})"), ApiError::MissingField);
    EXPECT_EQ(playError(R"({"service_id":42})"), ApiError::MissingField);
}

// uses-cert: stamp GOLD FFCE-CCA9-2947-B064
TEST(PlayRequestCodec, RefusesAnIdentifierOutOfRange)
{
    EXPECT_EQ(playError(R"({"service_id":4294967296,"component_id":7})"),
              ApiError::OutOfRange);
    EXPECT_EQ(playError(R"({"service_id":42,"component_id":-1})"),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD FB73-3A95-A10D-2AE7
TEST(PlayRequestCodec, RefusesBrokenJson)
{
    EXPECT_EQ(playError(""), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 740B-BD7A-6C55-3D55
TEST(SeekRequestCodec, ReadsBothDirections)
{
    EXPECT_EQ(api::parseSeekRequest(R"({"direction":"up"})"),
              api::SeekDirection::Up);
    EXPECT_EQ(api::parseSeekRequest(R"({"direction":"down"})"),
              api::SeekDirection::Down);
}

// uses-cert: stamp GOLD D02D-0623-D8C0-761B
TEST(SeekRequestCodec, GoesUpWhenNothingIsAsked)
{
    for (const char *body :
         {"", "down", "{}", R"({"direction":""})", R"({"direction":1})"}) {
        EXPECT_EQ(api::parseSeekRequest(body), api::SeekDirection::Up)
            << body;
    }
}

// uses-cert: stamp GOLD 0580-C5FF-905F-31AE
TEST(SeekRequestCodec, RefusesAnotherDirection)
{
    const auto request =
        api::parseSeekRequest(R"({"direction":"sideways"})");
    ASSERT_FALSE(request.has_value());
    EXPECT_EQ(request.error(), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD DEA3-2F83-9114-6AC4
TEST(SeekRequestCodec, RefusesBrokenJson)
{
    const auto request = api::parseSeekRequest(R"({"direction":)");
    ASSERT_FALSE(request.has_value());
    EXPECT_EQ(request.error(), ApiError::InvalidJson);
}

}  // namespace
