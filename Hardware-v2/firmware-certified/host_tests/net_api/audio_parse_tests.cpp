// uses-cert: stamp-file GOLD 7093-0527-5D9F-715B
/// @file
/// Contract tests of PUT /api/audio/profile.

#include <gtest/gtest.h>

#include <string>

#include "api/audio_codec.hpp"
#include "api_test_constants.hpp"
#include "audio_test_profile.hpp"

namespace {

using api::ApiError;

/// The factory body with one piece of it replaced.
// uses-cert: stamp GOLD C322-3A29-B64A-A624
std::string factoryWith(const std::string &from, const std::string &to)
{
    std::string body = api_test::kFactoryBody;
    const std::size_t at = body.find(from);
    EXPECT_NE(at, std::string::npos) << from;
    return body.replace(at, from.size(), to);
}

/// Why the body is refused.
// uses-cert: stamp GOLD E8F4-4973-409E-D13F
ApiError refusal(const std::string &body)
{
    const auto profile = api::parseAudioProfile(body);
    EXPECT_FALSE(profile.has_value()) << body;
    return profile.error_or(ApiError::TooLarge);
}

/// The profile of a body that must be accepted.
// uses-cert: stamp GOLD 7BA0-0886-2BDF-88B8
api::AudioProfileView accepted(const std::string &body)
{
    const auto profile = api::parseAudioProfile(body);
    EXPECT_TRUE(profile.has_value()) << body;
    return profile.value_or(api::AudioProfileView{});
}

// uses-cert: stamp GOLD F4CA-FC48-0A94-8B4A
TEST(AudioProfileParser, ReadsBackWhatIsWritten)
{
    api::AudioProfileView sent = api_test::factoryProfile();
    sent.source = api::AudioSource::Bluetooth;
    sent.master = {api_test::kLeftDb, api_test::kRightDb};
    sent.eq[2] = {api_test::kBandGain, api_test::kBandHz, api_test::kBandQ};
    sent.enhancements = {api_test::kStereo, api_test::kBass};
    const std::string body = api::serializeAudioProfile(sent);
    const api::AudioProfileView read = accepted(body);
    api::AudioProfileView expected = sent;
    expected.eq[0].locked = false;
    EXPECT_EQ(api::serializeAudioProfile(read),
              api::serializeAudioProfile(expected));
}

// uses-cert: stamp GOLD A077-29F9-2235-951B
TEST(AudioProfileParser, ReadsTheBodyTheAppSends)
{
    const api::AudioProfileView read = accepted(factoryWith(
        R"("q":1.414,"locked":true)", R"("q":1.4139999999999999)"));
    EXPECT_DOUBLE_EQ(read.eq[0].q, api_test::kFineQ);
    EXPECT_FALSE(read.eq[0].locked);
    EXPECT_EQ(read.source, api::AudioSource::Radio);
}

// uses-cert: stamp GOLD A2DA-28BD-EF6A-7774
TEST(AudioProfileParser, AcceptsTheEndsOfTheRanges)
{
    const api::AudioProfileView read = accepted(factoryWith(
        R"("gain_db":0,"center_hz":20,"q":1.414)",
        R"("gain_db":-96,"center_hz":20000.5,"q":0.2)"));
    EXPECT_DOUBLE_EQ(read.eq[0].gainDb, api_test::kLowestDb);
    EXPECT_EQ(read.eq[0].centerHz, api_test::kHighestHz);
    const api::AudioProfileView loud =
        accepted(factoryWith(R"("left_db":0)", R"("left_db":12)"));
    EXPECT_DOUBLE_EQ(loud.master.leftDb, api_test::kHighestDb);
}

// uses-cert: stamp GOLD 402C-C80A-7931-E3E6
TEST(AudioProfileParser, DefaultsAbsentEnhancements)
{
    const api::AudioProfileView read = accepted(factoryWith(
        R"(,"enhancements":{"stereo_level":0,"bass_level":0})", ""));
    EXPECT_EQ(read.enhancements.stereoLevel, 0);
    EXPECT_EQ(read.enhancements.bassLevel, 0);
}

// uses-cert: stamp GOLD ABF4-94D2-9476-EC52
TEST(AudioProfileParser, RefusesBrokenJson)
{
    EXPECT_EQ(refusal("not json"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD CCC4-503C-397E-1B7C
TEST(AudioProfileParser, RefusesAMissingSource)
{
    EXPECT_EQ(refusal(factoryWith("active_source", "source")),
              ApiError::MissingField);
}

// uses-cert: stamp GOLD 0399-8BBE-5F15-F67E
TEST(AudioProfileParser, RefusesAnUnknownSource)
{
    EXPECT_EQ(refusal(factoryWith("\"radio\"", "\"tape\"")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD EFEF-99D9-7504-BDB5
TEST(AudioProfileParser, RefusesTheEsp32SourceAsUnknown)
{
    EXPECT_EQ(refusal(factoryWith("\"radio\"", "\"esp32\"")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 0C48-2145-15CD-2B4B
TEST(AudioProfileParser, ReadsBackEverySourceTheAppKnows)
{
    for (const api::AudioSource source :
         {api::AudioSource::Radio, api::AudioSource::Bluetooth,
          api::AudioSource::Beep}) {
        api::AudioProfileView sent = api_test::factoryProfile();
        sent.source = source;
        EXPECT_EQ(accepted(api::serializeAudioProfile(sent)).source, source);
    }
}

// uses-cert: stamp GOLD 39E4-10D5-9CCA-FCCE
TEST(AudioProfileParser, RefusesAMissingMasterChannel)
{
    EXPECT_EQ(refusal(factoryWith("right_db", "right")),
              ApiError::MissingField);
}

// uses-cert: stamp GOLD 6BE6-065E-8D71-E278
TEST(AudioProfileParser, RefusesAMasterOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("left_db":0)", R"("left_db":12.5)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 052D-6F05-DC16-10CB
TEST(AudioProfileParser, RefusesAGainOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("gain_db":0)", R"("gain_db":-96.5)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD BA4B-3189-4EFF-D73E
TEST(AudioProfileParser, RefusesACentreOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"(hz":20,)", R"(hz":19,)")),
              ApiError::OutOfRange);
    EXPECT_EQ(refusal(factoryWith(R"(hz":20,)", R"(hz":20001,)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 173C-BADB-6243-D82C
TEST(AudioProfileParser, RefusesAQOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("q":1.414)", R"("q":0.1)")),
              ApiError::OutOfRange);
    EXPECT_EQ(refusal(factoryWith(R"("q":1.414)", R"("q":10.1)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD DA3C-9DA5-B4CB-CAE9
TEST(AudioProfileParser, RefusesFewerThanSixBands)
{
    EXPECT_EQ(refusal(factoryWith(
                  R"(,{"gain_db":0,"center_hz":8000,"q":1,"locked":false})",
                  "")),
              ApiError::MissingField);
}

// uses-cert: stamp GOLD 5C92-F8BE-CF73-E603
TEST(AudioProfileParser, RefusesABandThatIsNotAnObject)
{
    EXPECT_EQ(refusal(factoryWith(
                  R"({"gain_db":0,"center_hz":8000,"q":1,"locked":false})",
                  "8")),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD 1846-0057-A06E-175C
TEST(AudioProfileParser, RefusesALevelOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("bass_level":0)",
                                  R"("bass_level":101)")),
              ApiError::OutOfRange);
    EXPECT_EQ(refusal(factoryWith(R"("stereo_level":0)",
                                  R"("stereo_level":-1)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD A69D-2BD1-324D-259A
TEST(AudioProfileParser, RefusesHalfOfTheEnhancements)
{
    EXPECT_EQ(refusal(factoryWith(R"(,"bass_level":0)", "")),
              ApiError::MissingField);
}

}  // namespace
