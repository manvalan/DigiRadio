// uses-cert: stamp-file GOLD 828C-EA83-35EE-92ED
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
// uses-cert: stamp GOLD 6657-B86A-9797-6D44
struct Rig {
    api_test::FakeRadioCalibration calibration;
    api_test::FakeCommandGate gate;
    api::AntennaCalibrationEndpoint endpoint{calibration, gate};

    // uses-cert: stamp GOLD E420-D8C6-BAB9-8822
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

/// Reads a body that must be taken.
// uses-cert: stamp GOLD DF48-B2BB-FB10-148E
api::AntennaCalibration taken(const std::string& body)
{
    const auto read = api::parseAntennaCalibration(body);
    EXPECT_TRUE(read.has_value()) << body;
    return read.value_or(api::AntennaCalibration{});
}

}  // namespace

// uses-cert: stamp GOLD 9BA7-06A5-8406-3018
TEST(AntennaCalibration, TheBandIsFmUnlessDabIsNamed)
{
    EXPECT_EQ(taken(kBody).band, api::TunerBand::Fm);
    EXPECT_EQ(taken(R"({"antcap":1,"band":""})").band, api::TunerBand::Fm);
    EXPECT_EQ(taken(R"({"antcap":1,"band":"fm"})").band, api::TunerBand::Fm);
    EXPECT_EQ(taken(R"({"antcap":1,"band":"dab"})").band,
              api::TunerBand::Dab);
}

// uses-cert: stamp GOLD 38BF-59A2-1CB5-E376
TEST(AntennaCalibration, TheWholeRangeOfTheCapacitorIsTaken)
{
    EXPECT_EQ(taken(kBody).cap.value().value(), api_test::kCap);
    EXPECT_EQ(taken(R"({"antcap":0})").cap.value().value(), 0);
    EXPECT_EQ(taken(R"({"antcap":128})").cap.value().value(),
              api_test::kLargestCap);
}

// uses-cert: stamp GOLD 21B7-F756-FB99-88BC
TEST(AntennaCalibration, TheSavedAnswerIsTheLegacyOne)
{
    EXPECT_EQ(api::serializeAntennaSaved(taken(kBody)),
              R"({"status":"saved","band":"fm","antcap":37})");
}

// uses-cert: stamp GOLD DECC-3EE1-13CB-D365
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

// uses-cert: stamp GOLD 1FBB-A79C-7807-9D65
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

// uses-cert: stamp GOLD 850D-155E-5754-93F4
TEST(AntennaCalibration, AFailureOfThePortAnswersAsTheTuner)
{
    Rig rig;
    for (const api::PortFailure failure : api_test::kAllFailures) {
        rig.calibration.failure = failure;

        api_test::expectFailure(rig.post(kBody), api::PortDomain::Tuner,
                                failure);
    }
}

// uses-cert: stamp GOLD F9D2-EBDB-4A0A-AA08
TEST(AntennaCalibration, ARefusedCommandOrMethodNeverReachesThePort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.post(kBody));
    EXPECT_TRUE(rig.calibration.saved.empty());
}
