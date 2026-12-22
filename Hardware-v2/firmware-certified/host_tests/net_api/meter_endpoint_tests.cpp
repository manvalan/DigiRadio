// uses-cert: stamp-file GOLD DEE8-4F5C-FC22-94EA
/// @file
/// GET /api/audio/levels and /api/dsp/vu.
#include <gtest/gtest.h>

#include "api/meter_endpoints.hpp"
#include "api_sound_test_samples.hpp"
#include "endpoint_test_support.hpp"
#include "fake_level_meters.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

/// What the legacy firmware prints of the sample levels.
constexpr char kLevels[] =
    R"({"radio_in_left_db":-12.3457,"radio_in_right_db":-6,)"
    R"("bluetooth_in_left_db":-120,"bluetooth_in_right_db":-0.5,)"
    R"("output_left_db":0,"output_right_db":-18.25})";

/// The meters as the legacy firmware prints them, one decimal each.
constexpr char kVu[] =
    R"({"radio":[-12.3,-6.0],"bt":[-120.0,-0.5],"esp32":[0.0,-18.2],)"
    R"("out_bt":[-12.3,-6.0],"out_line":[-120.0,-0.5],)"
    R"("bands":[0.0,-18.2,-12.3,-6.0,-120.0]})";

/// The endpoints over their fakes.
// uses-cert: stamp GOLD 9CBB-2A8F-A4C1-752D
struct Rig {
    api_test::FakeLevelMeters meters;
    api_test::FakeCommandGate gate;
    api::LevelsEndpoint levels{meters, gate};
    api::VuEndpoint vu{meters, gate};
};

/// Reads the route.
// uses-cert: stamp GOLD 13B8-E8B2-DBEF-31DB
boot::HttpResponse get(boot::IEndpoint& endpoint)
{
    return endpoint.handle(requestOf(HttpMethod::Get));
}

}  // namespace

// uses-cert: stamp GOLD 6821-EBD5-FCB6-A66B
TEST(LevelsApi, AnswersTheSixLevelsInTheLegacyFormat)
{
    Rig rig;
    rig.meters.measured = api_test::sampleLevels();

    const auto response = get(rig.levels);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kLevels);
    EXPECT_EQ(rig.meters.reads, 1);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::DspRead);
}

// uses-cert: stamp GOLD D8BA-56E3-13D0-00CA
TEST(VuApi, AnswersEveryPairAndTheBandsWithOneDecimal)
{
    Rig rig;
    rig.meters.bars = api_test::sampleVu();

    EXPECT_EQ(get(rig.vu).body, kVu);
    EXPECT_EQ(rig.meters.reads, 1);
}

// uses-cert: stamp GOLD 1C77-48F1-383E-0C04
TEST(LevelsApi, AFailedReadIsDspFailed)
{
    Rig rig;
    rig.meters.failure = api::PortFailure::Timeout;

    const auto response = get(rig.levels);

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"dsp_failed"})");
}

// uses-cert: stamp GOLD 9859-2A29-74D5-1822
TEST(VuApi, ADspThatCannotBeReadIsTheLegacyUnavailableBody)
{
    Rig rig;
    rig.meters.failure = api::PortFailure::Unavailable;

    const auto response = get(rig.vu);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"error":"dsp_unavailable"})");
}

// uses-cert: stamp GOLD A4E2-0D1C-6BA1-EF4B
TEST(MeterApi, WithTheAnalogSectionOffBothAnswerAnalogOff)
{
    Rig rig;
    rig.meters.failure = api::PortFailure::AnalogOff;

    api_test::expectFailure(get(rig.levels), api::PortDomain::Audio,
                            api::PortFailure::AnalogOff);
    api_test::expectFailure(get(rig.vu), api::PortDomain::Audio,
                            api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD 2B45-A567-FED4-E3C4
TEST(MeterApi, ARefusedCommandAndAPostReadNothing)
{
    Rig rig;
    api_test::expectNotServed(rig.levels, HttpMethod::Post);
    api_test::expectNotServed(rig.vu, HttpMethod::Post);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(get(rig.levels));
    api_test::expectForbidden(get(rig.vu));
    EXPECT_EQ(rig.meters.reads, 0);
}
