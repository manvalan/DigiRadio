// uses-cert: stamp-file GOLD 1AA2-1E3C-22F3-3AED
/// @file
/// POST /api/tuner/calibrate-antenna.

#include <gtest/gtest.h>

#include <string>

#include "api/calibration_codec.hpp"
#include "api/calibration_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_radio_calibration.hpp"
#include "radio_test_constants.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kBody[] = R"({"antcap":37})";

/// The fake and the endpoint over it.
// uses-cert: stamp GOLD 04C0-653A-5E82-BFB0
struct Rig {
    api_test::FakeRadioCalibration calibration;
    api_test::FakeCommandGate gate;
    api::AntennaCalibrationEndpoint endpoint{calibration, gate};

    // uses-cert: stamp GOLD D5A8-69B5-82B6-144E
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

/// Reads a body that must be taken.
// uses-cert: stamp GOLD 0D9F-8B23-3E82-AE2C
api::AntennaCalibration taken(const std::string& body)
{
    const auto read = api::parseAntennaCalibration(body);
    EXPECT_TRUE(read.has_value()) << body;
    return read.value_or(api::AntennaCalibration{});
}

}  // namespace

// uses-cert: stamp GOLD 6E7D-5080-063F-066E
TEST(AntennaCalibration, TheBandIsFmUnlessDabIsNamed)
{
    EXPECT_EQ(taken(kBody).band, api::TunerBand::Fm);
    EXPECT_EQ(taken(R"({"antcap":1,"band":""})").band, api::TunerBand::Fm);
    EXPECT_EQ(taken(R"({"antcap":1,"band":"fm"})").band, api::TunerBand::Fm);
    EXPECT_EQ(taken(R"({"antcap":1,"band":"dab"})").band,
              api::TunerBand::Dab);
}

// uses-cert: stamp GOLD 4817-BB7A-2053-4E4D
TEST(AntennaCalibration, TheWholeRangeOfTheCapacitorIsTaken)
{
    EXPECT_EQ(taken(kBody).cap.value().value(), api_test::kCap);
    EXPECT_EQ(taken(R"({"antcap":0})").cap.value().value(), 0);
    EXPECT_EQ(taken(R"({"antcap":128})").cap.value().value(),
              api_test::kLargestCap);
}

// uses-cert: stamp GOLD 4212-4804-FA11-882A
TEST(AntennaCalibration, TheSavedAnswerIsTheLegacyOne)
{
    EXPECT_EQ(api::serializeAntennaSaved(taken(kBody)),
              R"({"status":"saved","band":"fm","antcap":37})");
}

// uses-cert: stamp GOLD DB88-E9A0-0C6B-DA94
TEST(AntennaCalibration, APostSavesTheSettingOnce)
{
    Rig rig;

    const auto response = rig.post(R"({"antcap":37,"band":"dab"})");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"status":"saved","band":"dab","antcap":37})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::RadioCalibrate);
    ASSERT_EQ(rig.calibration.saved.size(), 1U);
    EXPECT_EQ(rig.calibration.saved.front().band, api::TunerBand::Dab);
}

// uses-cert: stamp GOLD 8DB2-A622-117E-A1CB
TEST(AntennaCalibration, ARefusedBodySavesNothing)
{
    Rig rig;
    for (const char* body :
         {"", "{}", "x", R"({"antcap":129})", R"({"antcap":-1})",
          R"({"antcap":"3"})", R"({"antcap":3,"band":"am"})",
          R"({"antcap":3,"band":1})"}) {
        const auto response = rig.post(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"invalid_json"})") << body;
    }
    EXPECT_TRUE(rig.calibration.saved.empty());
}

// uses-cert: stamp GOLD A5D9-9B43-255B-C1B9
TEST(AntennaCalibration, AFailureOfThePortAnswersAsTheTuner)
{
    Rig rig;
    for (const api::PortFailure failure : api_test::kAllFailures) {
        rig.calibration.failure = failure;

        api_test::expectFailure(rig.post(kBody), api::PortDomain::Tuner,
                                failure);
    }
}

// uses-cert: stamp GOLD 9EAD-99B6-F078-3F4F
TEST(AntennaCalibration, ARefusedCommandOrMethodNeverReachesThePort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.post(kBody));
    EXPECT_TRUE(rig.calibration.saved.empty());
}
