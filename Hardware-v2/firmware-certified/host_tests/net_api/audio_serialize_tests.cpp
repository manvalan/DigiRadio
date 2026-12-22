// uses-cert: stamp-file GOLD 0BB7-AE79-FC22-0F9E
/// @file
/// Contract tests of GET /api/audio/profile.

#include <gtest/gtest.h>

#include <string>

#include "api/audio_codec.hpp"
#include "api/json_reader.hpp"
#include "api_test_constants.hpp"
#include "audio_test_profile.hpp"

namespace {

/// The members of one band that the app cannot do without.
// uses-cert: stamp GOLD 81FD-CD81-B868-BC7C
void expectBandMembers(const api::JsonArray &eq, std::size_t index)
{
    const auto band = eq.object(index);
    ASSERT_TRUE(band.has_value());
    EXPECT_TRUE(band->decimal("gain_db").has_value());
    EXPECT_TRUE(band->decimal("center_hz").has_value());
    EXPECT_TRUE(band->decimal("q").has_value());
    EXPECT_TRUE(band->boolean("locked").has_value());
}

// uses-cert: stamp GOLD 1B93-1A90-5CEF-E81F
TEST(AudioProfileSerializer, WritesTheLegacyFactoryBody)
{
    EXPECT_EQ(api::serializeAudioProfile(api_test::factoryProfile()),
              api_test::kFactoryBody);
}

// uses-cert: stamp GOLD 1040-3A83-011C-61B1
TEST(AudioProfileSerializer, WritesEverySourceToken)
{
    api::AudioProfileView profile = api_test::factoryProfile();
    profile.source = api::AudioSource::Bluetooth;
    EXPECT_NE(api::serializeAudioProfile(profile).find(
                  R"("active_source":"bluetooth")"),
              std::string::npos);
    profile.source = api::AudioSource::Beep;
    EXPECT_NE(api::serializeAudioProfile(profile).find(
                  R"("active_source":"beep")"),
              std::string::npos);
}

// uses-cert: stamp GOLD 4822-CBBA-49E5-CA8D
TEST(AudioProfileSerializer, WritesTheEsp32SourceAsRadio)
{
    api::AudioProfileView profile = api_test::factoryProfile();
    profile.source = api::AudioSource::Esp32;
    EXPECT_EQ(api::serializeAudioProfile(profile), api_test::kFactoryBody);
}

// uses-cert: stamp GOLD 6F0E-B664-7C90-A1A3
TEST(AudioProfileSerializer, HasEveryMemberTheAppRequires)
{
    const std::string body =
        api::serializeAudioProfile(api_test::factoryProfile());
    const auto profile = api::JsonReader::parse(body);
    ASSERT_TRUE(profile.has_value());
    EXPECT_TRUE(profile->text("active_source").has_value());
    const auto master = profile->object("master");
    ASSERT_TRUE(master.has_value());
    EXPECT_TRUE(master->decimal("left_db").has_value());
    EXPECT_TRUE(master->decimal("right_db").has_value());
    EXPECT_TRUE(profile->object("enhancements").has_value());
    const auto eq = profile->array("eq");
    ASSERT_TRUE(eq.has_value());
    ASSERT_EQ(eq->size(), api::kEqBandCount);
    for (std::size_t index = 0; index < eq->size(); ++index) {
        expectBandMembers(*eq, index);
    }
}

}  // namespace
