// uses-cert: stamp-file GOLD 3ED8-D94E-7618-5659
/// @file
/// Every answer the iOS app decodes carries the members its models cannot do
/// without, with a kind its decoder accepts.

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "api/audio_codec.hpp"
#include "api/json_reader.hpp"
#include "api/station_codec.hpp"
#include "api/tuner_codec.hpp"
#include "api_test_constants.hpp"
#include "audio_test_profile.hpp"
#include "station_test_values.hpp"
#include "status_contract_checks.hpp"

namespace {

/// gain_db, center_hz and q of every EQBandState.
// uses-cert: stamp GOLD 7405-B5BB-1842-B703
void expectBands(const api::JsonArray &bands)
{
    ASSERT_EQ(bands.size(), api::kEqBandCount);
    for (std::size_t index = 0; index < bands.size(); ++index) {
        const auto band = bands.object(index);
        ASSERT_TRUE(band.has_value());
        EXPECT_TRUE(band->decimal("gain_db").has_value());
        EXPECT_TRUE(band->decimal("center_hz").has_value());
        EXPECT_TRUE(band->decimal("q").has_value());
    }
}

/// left_db and right_db of MasterVolumeState.
// uses-cert: stamp GOLD F3A1-97F0-6436-9632
void expectMaster(const api::JsonObject &profile)
{
    const auto master = profile.object("master");
    ASSERT_TRUE(master.has_value());
    EXPECT_TRUE(master->decimal("left_db").has_value());
    EXPECT_TRUE(master->decimal("right_db").has_value());
}

/// The first element of a list member, which must be there.
// uses-cert: stamp GOLD 1DC5-C354-856A-6A0D
std::expected<api::JsonObject, api::ApiError> firstOf(
    const std::string &body, std::string_view name)
{
    return api::JsonReader::parse(body)
        .and_then([name](const api::JsonObject &object) {
            return object.array(name);
        })
        .and_then(
            [](const api::JsonArray &list) { return list.object(0); });
}

// uses-cert: stamp GOLD FDC4-4297-203B-80AD
TEST(AppResponses, StatusWithNothingKnownHasNullParts)
{
    const std::string body = api::serializeTunerStatus({});
    const auto status = api::JsonReader::parse(body);

    ASSERT_TRUE(status.has_value());
    api_test::expectRequiredMembers(*status);
    EXPECT_NE(body.find(R"("fm":null,"dab":null)"), std::string::npos);
}

// uses-cert: stamp GOLD 9B5A-C127-10AD-BF61
TEST(AppResponses, ServicesHaveIdentifiersAndLabel)
{
    const api::DabServiceView service{api_test::kServiceId,
                                      api_test::kComponentId, ""};
    const std::string body = api::serializeServices({&service, 1});
    const auto first = firstOf(body, "services");

    ASSERT_TRUE(first.has_value()) << body;
    EXPECT_TRUE(first->integer("service_id").has_value());
    EXPECT_TRUE(first->integer("component_id").has_value());
    EXPECT_TRUE(first->text("label").has_value());
}

// uses-cert: stamp GOLD 144B-F158-8FC7-B3BC
TEST(AppResponses, SeekHasAWholeFrequency)
{
    const std::string body = api::serializeSeekResult(
        core::Frequency<core::kHz>{api_test::kFmKhz});
    const auto answer = api::JsonReader::parse(body);

    ASSERT_TRUE(answer.has_value());
    EXPECT_TRUE(answer->integer("frequency_khz").has_value());
}

// uses-cert: stamp GOLD 6737-C1F6-85E6-5557
TEST(AppResponses, ProfileHasEveryRequiredMember)
{
    const std::string body =
        api::serializeAudioProfile(api_test::factoryProfile());
    const auto profile = api::JsonReader::parse(body);

    ASSERT_TRUE(profile.has_value());
    EXPECT_TRUE(profile->text("active_source").has_value());
    EXPECT_TRUE(profile->object("enhancements").has_value());
    expectMaster(*profile);
    const auto bands = profile->array("eq");
    ASSERT_TRUE(bands.has_value());
    expectBands(*bands);
}

// uses-cert: stamp GOLD FA80-A4A6-9D84-E198
TEST(AppResponses, StationsHaveNameAndBand)
{
    const std::array stations{api_test::jazzStation(),
                              api_test::bbcStation()};
    const std::string body = api::serializeStations(stations);
    const auto first = firstOf(body, "stations");

    ASSERT_TRUE(first.has_value()) << body;
    EXPECT_TRUE(first->text("name").has_value());
    EXPECT_TRUE(first->text("band").has_value());
}

}  // namespace
