// uses-cert: stamp-file GOLD 1558-7658-DB97-3E64
/// @file
/// Contract tests of GET /api/tuner/status.

#include <gtest/gtest.h>

#include <string>

#include "api/json_reader.hpp"
#include "api/tuner_codec.hpp"
#include "api_test_constants.hpp"

namespace {

/// The FM status of the legacy serialise test.
// uses-cert: stamp GOLD 0063-CE1A-6741-78B6
api::TunerStatusView fmStatus()
{
    api::FmPartView fm;
    fm.signal = {api_test::kFmKhz, api_test::kRssi, api_test::kSnr, {}, true};
    return {true, api::TunerBand::Fm, true, api_test::kVolume, fm, {}};
}

/// The DAB status of the legacy playing test.
// uses-cert: stamp GOLD 89DB-0FDD-1892-D140
api::TunerStatusView dabStatus()
{
    api::DabPartView dab;
    dab.signal.freqIndex = api_test::kDabIndex;
    dab.programme.serviceId = api_test::kServiceId;
    dab.programme.componentId = api_test::kComponentId;
    return {true, api::TunerBand::Dab, true, api_test::kVolume, {}, dab};
}

/// The members the app cannot do without are present and typed.
// uses-cert: stamp GOLD E893-C54F-27ED-03C8
void expectRequiredMembers(const api::JsonObject &status)
{
    EXPECT_TRUE(status.boolean("booted").has_value());
    EXPECT_TRUE(status.text("band").has_value());
    EXPECT_TRUE(status.boolean("locked").has_value());
    EXPECT_TRUE(status.integer("volume").has_value());
}

// uses-cert: stamp GOLD 60A8-2DED-DFA1-7D15
TEST(TunerStatusCodec, WritesTheLegacyFmBody)
{
    EXPECT_EQ(api::serializeTunerStatus(fmStatus()),
              R"({"booted":true,"band":"fm","locked":true,"volume":40,)"
              R"("fm":{"frequency_khz":101500,"rssi_dbuv":-20,)"
              R"("snr_db":25,"stereo":true},"dab":null})");
}

// uses-cert: stamp GOLD 8F62-A267-4096-2E0A
TEST(TunerStatusCodec, WritesTheLegacyDabBody)
{
    EXPECT_EQ(api::serializeTunerStatus(dabStatus()),
              R"({"booted":true,"band":"dab","locked":true,"volume":40,)"
              R"("dab":{"freq_index":12,"playing_service_id":42,)"
              R"("playing_component_id":7},"fm":null})");
}

// uses-cert: stamp GOLD EEE5-D118-FBD9-59B7
TEST(TunerStatusCodec, WritesEveryFmMemberInTheLegacyOrder)
{
    api::TunerStatusView status = fmStatus();
    status.fm->signal.freqOffPpm = api_test::kFreqOff;
    status.fm->rds = {"RAI \"1\"", "text", {"song", "band"},
                      api_test::kProgramId, {api_test::kFmKhz}};
    const std::string body = api::serializeTunerStatus(status);
    EXPECT_NE(body.find(R"("freqoff_ppm":-4,"stereo":true,)"
                        R"("station_name":"RAI \"1\"","radiotext":"text",)"
                        R"("rt_plus":{"title":"song","artist":"band"},)"
                        R"("pi":21,"af_khz":[101500]})"),
              std::string::npos)
        << body;
}

// uses-cert: stamp GOLD BB29-72D8-6C7C-B687
TEST(TunerStatusCodec, WritesEveryDabMemberInTheLegacyOrder)
{
    api::TunerStatusView status = dabStatus();
    status.dab->signal = {api_test::kDabIndex, api_test::kFicQuality,
                          api_test::kSnr, api_test::kRssi};
    status.dab->programme.dynamicLabel = "now";
    status.dab->programme.dlPlus.artist = "band";
    status.dab->programme.slideId = api_test::kSlideId;
    const std::string body = api::serializeTunerStatus(status);
    EXPECT_NE(body.find(R"("fic_quality":90,"cnr_db":25,"rssi_dbuv":-20,)"),
              std::string::npos)
        << body;
    EXPECT_NE(body.find(R"("dynamic_label":"now",)"
                        R"("dl_plus":{"artist":"band"},"slide_id":3})"),
              std::string::npos)
        << body;
}

// uses-cert: stamp GOLD D888-0BE2-A569-5941
TEST(TunerStatusCodec, WritesNullForAnAbsentPart)
{
    api::TunerStatusView status;
    EXPECT_EQ(api::serializeTunerStatus(status),
              R"({"booted":false,"band":"fm","locked":false,"volume":0,)"
              R"("fm":null,"dab":null})");
}

// uses-cert: stamp GOLD 9EE9-E4C8-5A1C-5457
TEST(TunerStatusCodec, HasEveryMemberTheAppRequiresOnFm)
{
    const std::string body = api::serializeTunerStatus(fmStatus());
    const auto status = api::JsonReader::parse(body);
    ASSERT_TRUE(status.has_value());
    expectRequiredMembers(*status);
    const auto fm = status->object("fm");
    ASSERT_TRUE(fm.has_value());
    EXPECT_TRUE(fm->integer("frequency_khz").has_value());
}

// uses-cert: stamp GOLD 746C-8148-8147-EEB6
TEST(TunerStatusCodec, HasEveryMemberTheAppRequiresOnDab)
{
    const std::string body = api::serializeTunerStatus(dabStatus());
    const auto status = api::JsonReader::parse(body);
    ASSERT_TRUE(status.has_value());
    expectRequiredMembers(*status);
    const auto dab = status->object("dab");
    ASSERT_TRUE(dab.has_value());
    EXPECT_TRUE(dab->integer("freq_index").has_value());
}

}  // namespace
