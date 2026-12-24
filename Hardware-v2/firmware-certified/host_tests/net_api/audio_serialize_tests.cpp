// uses-cert: stamp-file GOLD E550-6D90-AAAB-4D01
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
// uses-cert: stamp GOLD 8AEA-12B1-2A2D-A1F5
void expectBandMembers(const api::JsonArray &eq, std::size_t index)
{
    const auto band = eq.object(index);
    ASSERT_TRUE(band.has_value());
    EXPECT_TRUE(band->decimal("gain_db").has_value());
    EXPECT_TRUE(band->decimal("center_hz").has_value());
    EXPECT_TRUE(band->decimal("q").has_value());
    EXPECT_TRUE(band->boolean("locked").has_value());
}

// uses-cert: stamp GOLD B01E-CB0B-5038-CC77
TEST(AudioProfileSerializer, WritesTheLegacyFactoryBody)
{
    EXPECT_EQ(api::serializeAudioProfile(api_test::factoryProfile()),
              api_test::kFactoryBody);
}

// uses-cert: stamp GOLD AD93-CF5D-86C3-0825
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

// uses-cert: stamp GOLD E35B-6EEC-FDC9-04F7
TEST(AudioProfileSerializer, WritesTheEsp32SourceAsRadio)
{
    api::AudioProfileView profile = api_test::factoryProfile();
    profile.source = api::AudioSource::Esp32;
    EXPECT_EQ(api::serializeAudioProfile(profile), api_test::kFactoryBody);
}

// uses-cert: stamp GOLD F309-0558-3745-9DF4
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
