// uses-cert: stamp-file GOLD 8B14-FFF5-694F-B8E7
/// @file
/// POST /api/tuner/xtal-calibrate.

#include <gtest/gtest.h>

#include <string>

#include "api/calibration_codec.hpp"
#include "api/calibration_endpoints.hpp"
#include "api/long_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_radio_calibration.hpp"
#include "radio_test_constants.hpp"
#include "roaming_fakes.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kBody[] =
    R"({"xtal_freq_hz":19199750,"ibias":72,"ctun":5})";

/// The fakes and the endpoint over them.
// uses-cert: stamp GOLD CE9A-DEB4-D8D9-F176
struct Rig {
    api_test::FakeRadioCalibration calibration;
    api_test::FakeCommandGate gate;
    roam_test::FakeOta update;
    api::CrystalCalibrationEndpoint endpoint{calibration, gate, update};
    api_test::LongAsEndpoint served{endpoint};

    // uses-cert: stamp GOLD 5BD2-31C9-1F13-9FA5
    boot::HttpResponse post(const std::string& body)
    {
        return served.handle(requestOf(HttpMethod::Post, body));
    }
};

}  // namespace

// uses-cert: stamp GOLD 0FD9-5131-DD13-8DE7
TEST(CrystalApply, TheThreeValuesAreRead)
{
    const auto read = api::parseCrystalChange(kBody);

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->frequency.value().value(), api_test::kCrystalHz);
    EXPECT_EQ(read->bias.value().value(), api_test::kBias);
    EXPECT_EQ(read->trim.value().value(), api_test::kTrim);
}

// uses-cert: stamp GOLD 20FF-3194-E900-4D02
TEST(CrystalApply, APartialOrOutOfRangeBodyWritesNothing)
{
    Rig rig;
    for (const char* body :
         {"", "{}", R"({"ibias":72,"ctun":5})",
          R"({"xtal_freq_hz":19199750,"ctun":5})",
          R"({"xtal_freq_hz":19199750,"ibias":72})",
          R"({"xtal_freq_hz":19199039,"ibias":72,"ctun":5})",
          R"({"xtal_freq_hz":19200961,"ibias":72,"ctun":5})",
          R"({"xtal_freq_hz":19199750,"ibias":128,"ctun":5})",
          R"({"xtal_freq_hz":19199750,"ibias":72,"ctun":64})",
          R"({"xtal_freq_hz":19199750,"ibias":-1,"ctun":5})"}) {
        const auto response = rig.post(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"invalid_json"})") << body;
    }
    EXPECT_TRUE(rig.calibration.applies.changes.empty());
}

// uses-cert: stamp GOLD 377D-7F6A-99D9-F1A7
TEST(CrystalApply, TheConfirmedValuesAreAppliedWithinTenSeconds)
{
    Rig rig;

    const auto response = rig.post(kBody);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"status":"recalibrated","ibias":72,"ctun":5,)"
              R"("xtal_freq_hz":19199750,"persisted":true})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::RadioCalibrate);
    EXPECT_EQ(rig.calibration.applies.changes.size(), 1U);
    EXPECT_EQ(rig.calibration.applies.deadlines,
              std::vector{api::kXtalCalibrateDeadline});
}

// uses-cert: stamp GOLD ADEE-11FB-4F4A-F453
TEST(CrystalApply, AValueThatWasNotSavedSaysSo)
{
    Rig rig;
    rig.calibration.persisted = api::PersistOutcome::NotPersisted;

    const auto response = rig.post(kBody);

    EXPECT_NE(response.body.find(R"("persisted":false)"), std::string::npos)
        << response.body;
}

// uses-cert: stamp GOLD C2B1-0267-9637-A945
TEST(CrystalApply, AValueNeverMeasuredIsAConflict)
{
    Rig rig;
    rig.calibration.crystalFailure = api::CalibrationFailure::NotMeasured;

    const auto response = rig.post(kBody);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"not_measured"})");
}

// uses-cert: stamp GOLD 2BCC-8D46-AAE1-28CD
TEST(CrystalApply, WithTheAnalogSectionOffTheAnswerIs503)
{
    Rig rig;
    rig.calibration.crystalFailure = api::CalibrationFailure::AnalogOff;

    EXPECT_EQ(rig.post(kBody).status, HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD C2A8-EEBC-9E40-FA4A
TEST(CrystalApply, DuringAnUpdateItIsBusyAndWritesNothing)
{
    Rig rig;
    rig.update.startUpdate();

    const auto response = rig.post(kBody);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"busy"})");
    EXPECT_TRUE(rig.calibration.applies.changes.empty());
}

// uses-cert: stamp GOLD DE94-92D2-D1C7-7D0C
TEST(CrystalApply, AnUpdateThatStartsWhileTheRequestWaitsStopsIt)
{
    Rig rig;
    const auto request = requestOf(HttpMethod::Post, kBody);
    ASSERT_FALSE(rig.endpoint.refusal(request).has_value());
    rig.update.startUpdate();

    const auto response = rig.endpoint.complete(request);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_TRUE(rig.calibration.applies.changes.empty());
}

// uses-cert: stamp GOLD 98DE-0562-F055-7A47
TEST(CrystalApply, ARefusedCommandOrMethodNeverReachesThePort)
{
    Rig rig;
    api_test::expectNotServed(rig.served, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.post(kBody));
    EXPECT_TRUE(rig.calibration.applies.changes.empty());
}
