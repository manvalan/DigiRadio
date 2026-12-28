// uses-cert: stamp-file GOLD 35C5-7895-289A-DD57
/// @file
/// POST /api/tuner/xtal-calibrate.

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <utility>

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

/// The refusals of a body, as those of the crystal job (Verifica 1 on
/// PR 368): not JSON, a value missing, a value out of its limits.
constexpr auto kBodyRefusals =
    std::to_array<std::pair<const char*, const char*>>({
        {"", "invalid_json"},
        {"{}", "missing_field"},
        {R"({"ibias":72,"ctun":5})", "missing_field"},
        {R"({"xtal_freq_hz":19199750,"ctun":5})", "missing_field"},
        {R"({"xtal_freq_hz":19199750,"ibias":72})", "missing_field"},
        {R"({"xtal_freq_hz":19199039,"ibias":72,"ctun":5})", "invalid_input"},
        {R"({"xtal_freq_hz":19200961,"ibias":72,"ctun":5})", "invalid_input"},
        {R"({"xtal_freq_hz":19199750,"ibias":128,"ctun":5})", "invalid_input"},
        {R"({"xtal_freq_hz":19199750,"ibias":72,"ctun":64})", "invalid_input"},
        {R"({"xtal_freq_hz":19199750,"ibias":-1,"ctun":5})", "invalid_input"},
    });

/// A partial or out of range body writes nothing and says why.
// uses-cert: stamp GOLD 5EF6-C71E-AC55-FFE6
TEST(CrystalApply, APartialOrOutOfRangeBodyWritesNothing)
{
    Rig rig;
    for (const auto& [body, reason] : kBodyRefusals) {
        const auto response = rig.post(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  std::string(R"({"status":"error","reason":")") + reason +
                      R"("})")
            << body;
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

/// The refusals of the crystal job (Architetto, 28/12 05:45): the audio
/// off is 409 analog_off, a job under way 409 busy.
// uses-cert: stamp GOLD 8720-AD21-6ED7-EDAD
TEST(CrystalApply, TheAudioOffOrAJobUnderWayIsAConflict)
{
    for (const auto& [failure, reason] :
         std::to_array<std::pair<api::CalibrationFailure, const char*>>(
             {{api::CalibrationFailure::AnalogOff, "analog_off"},
              {api::CalibrationFailure::Busy, "busy"}})) {
        Rig rig;
        rig.calibration.crystalFailure = failure;

        const auto response = rig.post(kBody);

        EXPECT_EQ(response.status, HttpStatus::Conflict) << reason;
        EXPECT_EQ(response.body,
                  std::string(R"({"status":"error","reason":")") + reason +
                      R"("})");
    }
}

/// During an update it is forbidden, as every write of the job, and
/// writes nothing.
// uses-cert: stamp GOLD D2AB-2B95-2692-7B89
TEST(CrystalApply, DuringAnUpdateItIsForbiddenAndWritesNothing)
{
    Rig rig;
    rig.update.startUpdate();

    api_test::expectForbidden(rig.post(kBody));
    EXPECT_TRUE(rig.calibration.applies.changes.empty());
}

// uses-cert: stamp GOLD 3AC5-D605-12A3-4F32
TEST(CrystalApply, AnUpdateThatStartsWhileTheRequestWaitsStopsIt)
{
    Rig rig;
    const auto request = requestOf(HttpMethod::Post, kBody);
    ASSERT_FALSE(rig.endpoint.refusal(request).has_value());
    rig.update.startUpdate();

    const auto response = rig.endpoint.complete(request);

    api_test::expectForbidden(response);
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
