// uses-cert: stamp-file GOLD E818-CB90-11C4-6F0D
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
// uses-cert: stamp GOLD 8921-79C1-A6D4-D0E2
struct Rig {
    api_test::FakeRadioCalibration calibration;
    api_test::FakeCommandGate gate;
    roam_test::FakeOta update;
    api::CrystalCalibrationEndpoint endpoint{calibration, gate, update};
    api_test::LongAsEndpoint served{endpoint};

    // uses-cert: stamp GOLD A4B8-F419-F259-687A
    boot::HttpResponse post(const std::string& body)
    {
        return served.handle(requestOf(HttpMethod::Post, body));
    }
};

}  // namespace

// uses-cert: stamp GOLD F8FB-8441-66D5-B6A0
TEST(CrystalApply, TheThreeValuesAreRead)
{
    const auto read = api::parseCrystalChange(kBody);

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->frequency.value().value(), api_test::kCrystalHz);
    EXPECT_EQ(read->bias.value().value(), api_test::kBias);
    EXPECT_EQ(read->trim.value().value(), api_test::kTrim);
}

// uses-cert: stamp GOLD 7519-BDB0-B626-1415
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

// uses-cert: stamp GOLD AD85-33E0-22F4-01A6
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

// uses-cert: stamp GOLD 5E93-5272-49DA-905E
TEST(CrystalApply, AValueThatWasNotSavedSaysSo)
{
    Rig rig;
    rig.calibration.persisted = api::PersistOutcome::NotPersisted;

    const auto response = rig.post(kBody);

    EXPECT_NE(response.body.find(R"("persisted":false)"), std::string::npos)
        << response.body;
}

// uses-cert: stamp GOLD 336F-A9D3-62AB-82BF
TEST(CrystalApply, AValueNeverMeasuredIsAConflict)
{
    Rig rig;
    rig.calibration.crystalFailure = api::CalibrationFailure::NotMeasured;

    const auto response = rig.post(kBody);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"not_measured"})");
}

// uses-cert: stamp GOLD 09D9-0A4A-D9D1-098B
TEST(CrystalApply, WithTheAnalogSectionOffTheAnswerIs503)
{
    Rig rig;
    rig.calibration.crystalFailure = api::CalibrationFailure::AnalogOff;

    EXPECT_EQ(rig.post(kBody).status, HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD 884F-28A2-ABB6-ED47
TEST(CrystalApply, DuringAnUpdateItIsBusyAndWritesNothing)
{
    Rig rig;
    rig.update.startUpdate();

    const auto response = rig.post(kBody);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"busy"})");
    EXPECT_TRUE(rig.calibration.applies.changes.empty());
}

// uses-cert: stamp GOLD 03ED-2BBC-1644-330F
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

// uses-cert: stamp GOLD AA23-D827-C777-BBCC
TEST(CrystalApply, ARefusedCommandOrMethodNeverReachesThePort)
{
    Rig rig;
    api_test::expectNotServed(rig.served, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.post(kBody));
    EXPECT_TRUE(rig.calibration.applies.changes.empty());
}
