// uses-cert: stamp-file GOLD FA47-E7A2-89F2-8DDD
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
// uses-cert: stamp GOLD C130-65F3-2795-3DB7
std::string factoryWith(const std::string &from, const std::string &to)
{
    std::string body = api_test::kFactoryBody;
    const std::size_t at = body.find(from);
    EXPECT_NE(at, std::string::npos) << from;
    return body.replace(at, from.size(), to);
}

/// Why the body is refused.
// uses-cert: stamp GOLD B647-52ED-FCDA-3235
ApiError refusal(const std::string &body)
{
    const auto profile = api::parseAudioProfile(body);
    EXPECT_FALSE(profile.has_value()) << body;
    return profile.error_or(ApiError::TooLarge);
}

/// The profile of a body that must be accepted.
// uses-cert: stamp GOLD 8158-0597-5892-515E
api::AudioProfileView accepted(const std::string &body)
{
    const auto profile = api::parseAudioProfile(body);
    EXPECT_TRUE(profile.has_value()) << body;
    return profile.value_or(api::AudioProfileView{});
}

// uses-cert: stamp GOLD 09F4-DA61-D6BB-97B9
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

// uses-cert: stamp GOLD 065A-EB5F-3CC4-B78D
TEST(AudioProfileParser, ReadsTheBodyTheAppSends)
{
    const api::AudioProfileView read = accepted(factoryWith(
        R"("q":1.414,"locked":true)", R"("q":1.4139999999999999)"));
    EXPECT_DOUBLE_EQ(read.eq[0].q, api_test::kFineQ);
    EXPECT_FALSE(read.eq[0].locked);
    EXPECT_EQ(read.source, api::AudioSource::Radio);
}

// uses-cert: stamp GOLD 7DDE-E02A-05D3-FA13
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

// uses-cert: stamp GOLD 1F64-46EC-29A3-E682
TEST(AudioProfileParser, DefaultsAbsentEnhancements)
{
    const api::AudioProfileView read = accepted(factoryWith(
        R"(,"enhancements":{"stereo_level":0,"bass_level":0})", ""));
    EXPECT_EQ(read.enhancements.stereoLevel, 0);
    EXPECT_EQ(read.enhancements.bassLevel, 0);
}

// uses-cert: stamp GOLD 8640-FF3E-E228-DD6F
TEST(AudioProfileParser, RefusesBrokenJson)
{
    EXPECT_EQ(refusal("not json"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 194B-07F1-0FCF-6AB4
TEST(AudioProfileParser, RefusesAMissingSource)
{
    EXPECT_EQ(refusal(factoryWith("active_source", "source")),
              ApiError::MissingField);
}

// uses-cert: stamp GOLD F2EB-84E2-2C3E-DB0E
TEST(AudioProfileParser, RefusesAnUnknownSource)
{
    EXPECT_EQ(refusal(factoryWith("\"radio\"", "\"tape\"")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 7574-95E3-D151-2CDC
TEST(AudioProfileParser, RefusesTheEsp32SourceAsUnknown)
{
    EXPECT_EQ(refusal(factoryWith("\"radio\"", "\"esp32\"")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD C6DF-138F-78F4-ACE5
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

// uses-cert: stamp GOLD EFA9-180A-09B7-8FD3
TEST(AudioProfileParser, RefusesAMissingMasterChannel)
{
    EXPECT_EQ(refusal(factoryWith("right_db", "right")),
              ApiError::MissingField);
}

// uses-cert: stamp GOLD 3BB9-A339-1934-C534
TEST(AudioProfileParser, RefusesAMasterOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("left_db":0)", R"("left_db":12.5)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 19F1-E4EC-C5FE-A7E5
TEST(AudioProfileParser, RefusesAGainOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("gain_db":0)", R"("gain_db":-96.5)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 64ED-F19F-5F8F-4241
TEST(AudioProfileParser, RefusesACentreOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"(hz":20,)", R"(hz":19,)")),
              ApiError::OutOfRange);
    EXPECT_EQ(refusal(factoryWith(R"(hz":20,)", R"(hz":20001,)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 93F2-44CA-694F-8757
TEST(AudioProfileParser, RefusesAQOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("q":1.414)", R"("q":0.1)")),
              ApiError::OutOfRange);
    EXPECT_EQ(refusal(factoryWith(R"("q":1.414)", R"("q":10.1)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 7497-B10B-5B69-2086
TEST(AudioProfileParser, RefusesFewerThanSixBands)
{
    EXPECT_EQ(refusal(factoryWith(
                  R"(,{"gain_db":0,"center_hz":8000,"q":1,"locked":false})",
                  "")),
              ApiError::MissingField);
}

// uses-cert: stamp GOLD CDAE-1C94-8A94-D23D
TEST(AudioProfileParser, RefusesABandThatIsNotAnObject)
{
    EXPECT_EQ(refusal(factoryWith(
                  R"({"gain_db":0,"center_hz":8000,"q":1,"locked":false})",
                  "8")),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD 2AAF-860C-6258-0579
TEST(AudioProfileParser, RefusesALevelOutOfRange)
{
    EXPECT_EQ(refusal(factoryWith(R"("bass_level":0)",
                                  R"("bass_level":101)")),
              ApiError::OutOfRange);
    EXPECT_EQ(refusal(factoryWith(R"("stereo_level":0)",
                                  R"("stereo_level":-1)")),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 5165-E29D-9716-70AA
TEST(AudioProfileParser, RefusesHalfOfTheEnhancements)
{
    EXPECT_EQ(refusal(factoryWith(R"(,"bass_level":0)", "")),
              ApiError::MissingField);
}

}  // namespace
