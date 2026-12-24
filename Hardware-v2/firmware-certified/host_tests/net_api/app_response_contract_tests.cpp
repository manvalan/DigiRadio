// uses-cert: stamp-file GOLD EFA7-39D5-8162-F455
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
// uses-cert: stamp GOLD E8C6-7CB0-C5D2-785D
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
// uses-cert: stamp GOLD C601-5647-C8AC-7262
void expectMaster(const api::JsonObject &profile)
{
    const auto master = profile.object("master");
    ASSERT_TRUE(master.has_value());
    EXPECT_TRUE(master->decimal("left_db").has_value());
    EXPECT_TRUE(master->decimal("right_db").has_value());
}

/// The first element of a list member, which must be there.
// uses-cert: stamp GOLD 753D-111A-6F17-D05D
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

// uses-cert: stamp GOLD 79B4-2646-021A-E5F2
TEST(AppResponses, StatusWithNothingKnownHasNullParts)
{
    const std::string body = api::serializeTunerStatus({});
    const auto status = api::JsonReader::parse(body);

    ASSERT_TRUE(status.has_value());
    api_test::expectRequiredMembers(*status);
    EXPECT_NE(body.find(R"("fm":null,"dab":null)"), std::string::npos);
}

// uses-cert: stamp GOLD B279-460F-DBFF-4903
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

// uses-cert: stamp GOLD 992A-C524-B33A-A441
TEST(AppResponses, SeekHasAWholeFrequency)
{
    const std::string body = api::serializeSeekResult(
        core::Frequency<core::kHz>{api_test::kFmKhz});
    const auto answer = api::JsonReader::parse(body);

    ASSERT_TRUE(answer.has_value());
    EXPECT_TRUE(answer->integer("frequency_khz").has_value());
}

// uses-cert: stamp GOLD CBEE-CE5D-5BAC-9C9B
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

// uses-cert: stamp GOLD D7DF-088D-A1FA-2E0B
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
