// uses-cert: stamp-file GOLD F9E0-BBDB-E6F0-9F3F
/// @file
/// Contract tests of GET /api/tuner/status.

#include <gtest/gtest.h>

#include <string>

#include "api/json_reader.hpp"
#include "api/tuner_codec.hpp"
#include "api_test_constants.hpp"
#include "status_contract_checks.hpp"

namespace {

using api_test::expectRequiredMembers;

/// The FM status of the legacy serialise test.
// uses-cert: stamp GOLD 7685-9937-2807-8481
api::TunerStatusView fmStatus()
{
    api::FmPartView fm;
    fm.signal = {api_test::kFmKhz, api_test::kRssi, api_test::kSnr, {}, true};
    return {true, api::TunerBand::Fm, true, api_test::kVolume, fm, {}};
}

/// The DAB status of the legacy playing test.
// uses-cert: stamp GOLD 731C-DDCA-795C-28E6
api::TunerStatusView dabStatus()
{
    api::DabPartView dab;
    dab.signal.freqIndex = api_test::kDabIndex;
    dab.programme.serviceId = api_test::kServiceId;
    dab.programme.componentId = api_test::kComponentId;
    return {true, api::TunerBand::Dab, true, api_test::kVolume, {}, dab};
}

// uses-cert: stamp GOLD E0B6-1450-6FF5-900E
TEST(TunerStatusCodec, WritesTheLegacyFmBody)
{
    EXPECT_EQ(api::serializeTunerStatus(fmStatus()),
              R"({"booted":true,"band":"fm","locked":true,"volume":40,)"
              R"("fm":{"frequency_khz":101500,"rssi_dbuv":-20,)"
              R"("snr_db":25,"stereo":true},"dab":null})");
}

// uses-cert: stamp GOLD 6D3F-5522-8DD6-919E
TEST(TunerStatusCodec, WritesTheLegacyDabBody)
{
    EXPECT_EQ(api::serializeTunerStatus(dabStatus()),
              R"({"booted":true,"band":"dab","locked":true,"volume":40,)"
              R"("dab":{"freq_index":12,"playing_service_id":42,)"
              R"("playing_component_id":7},"fm":null})");
}

// uses-cert: stamp GOLD 8359-2BC0-5BF8-F1ED
TEST(TunerStatusCodec, WritesEveryFmMemberInTheLegacyOrder)
{
    api::TunerStatusView status = fmStatus();
    status.fm->signal.freqOff = core::Deviation<core::ppm>(api_test::kFreqOff);
    status.fm->rds = {"RAI \"1\"", "text",
                      {api::UiText{"song"}, api::UiText{"band"}},
                      *radio::RdsProgramId::make(api_test::kProgramId)};
    status.fm->rds.alternates.add(
        core::Frequency<core::kHz>{api_test::kFmKhz});
    const std::string body = api::serializeTunerStatus(status);
    EXPECT_NE(body.find(R"("freqoff_ppm":-4,"stereo":true,)"
                        R"("station_name":"RAI \"1\"","radiotext":"text",)"
                        R"("rt_plus":{"title":"song","artist":"band"},)"
                        R"("pi":21,"af_khz":[101500]})"),
              std::string::npos)
        << body;
}

/// PTY and clock time are the fields added after the legacy ones.
// uses-cert: stamp GOLD ED48-065A-231C-98AE
TEST(TunerStatusCodec, AddsProgrammeTypeAndClock)
{
    api::TunerStatusView status = fmStatus();
    status.fm->rds.programmeType =
        *radio::ProgrammeType::make(api_test::kProgrammeType);
    status.fm->rds.clockUtc =
        radio::UtcTime{core::Delay<core::s>{api_test::kClockSeconds}};
    const std::string body = api::serializeTunerStatus(status);
    EXPECT_NE(body.find(R"("stereo":true,"pty":10,"ct_utc":1797917400})"),
              std::string::npos)
        << body;
}

// uses-cert: stamp GOLD A2AB-1913-525F-E38D
TEST(TunerStatusCodec, WritesEveryDabMemberInTheLegacyOrder)
{
    api::TunerStatusView status = dabStatus();
    status.dab->signal = {api_test::kDabIndex, api_test::kFicQuality,
                          api_test::kSnr, api_test::kRssi};
    status.dab->programme.dynamicLabel = api::UiText{"now"};
    status.dab->programme.dlPlus.artist = api::UiText{"band"};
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

// uses-cert: stamp GOLD D6EB-C02E-47CF-AE58
TEST(TunerStatusCodec, WritesNullForAnAbsentPart)
{
    api::TunerStatusView status;
    EXPECT_EQ(api::serializeTunerStatus(status),
              R"({"booted":false,"band":"fm","locked":false,"volume":0,)"
              R"("fm":null,"dab":null})");
}

// uses-cert: stamp GOLD 6993-0899-BDE7-CDC3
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

// uses-cert: stamp GOLD 3423-1E5B-413E-D851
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
