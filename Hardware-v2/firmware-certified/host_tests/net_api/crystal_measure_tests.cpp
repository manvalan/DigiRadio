// uses-cert: stamp-file GOLD BB68-2197-D7A8-C5E3
/// @file
/// POST /api/tuner/xtal-measure and the failures of the calibration.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/calibration_codec.hpp"
#include "api/calibration_endpoints.hpp"
#include "api/long_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_radio_calibration.hpp"
#include "radio_test_constants.hpp"

namespace {

using api::CalibrationFailure;
using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using core::Frequency;
using core::kHz;

constexpr char kBody[] = R"({"frequency_khz":98400})";

/// A failure of the port and its answer.
// uses-cert: stamp GOLD 2ACB-7FF3-EFD0-98EE
struct Answer {
    CalibrationFailure failure;
    HttpStatus status;
    const char* reason;
};

constexpr auto kAnswers = std::to_array<Answer>({
    {CalibrationFailure::Unavailable, HttpStatus::ServiceUnavailable,
     "unavailable"},
    {CalibrationFailure::AnalogOff, HttpStatus::ServiceUnavailable,
     "analog_off"},
    {CalibrationFailure::Busy, HttpStatus::Conflict, "busy"},
    {CalibrationFailure::Timeout, HttpStatus::Conflict, "timeout"},
    {CalibrationFailure::Rejected, HttpStatus::Conflict, "rejected"},
    {CalibrationFailure::Listening, HttpStatus::Conflict, "listening"},
    {CalibrationFailure::WeakSignal, HttpStatus::UnprocessableContent,
     "weak_signal"},
    {CalibrationFailure::Unstable, HttpStatus::UnprocessableContent,
     "unstable"},
    {CalibrationFailure::StationsDisagree, HttpStatus::UnprocessableContent,
     "stations_disagree"},
    {CalibrationFailure::OutOfLimits, HttpStatus::UnprocessableContent,
     "out_of_limits"},
    {CalibrationFailure::BootFailed, HttpStatus::InternalError,
     "boot_failed"},
    {CalibrationFailure::TuneFailed, HttpStatus::BadGateway, "tune_failed"},
    {CalibrationFailure::NotMeasured, HttpStatus::Conflict, "not_measured"},
});

/// The fake and the endpoint over it.
// uses-cert: stamp GOLD 93EB-DACE-A028-1A2F
struct Rig {
    api_test::FakeRadioCalibration calibration;
    api_test::FakeCommandGate gate;
    api::CrystalMeasureEndpoint endpoint{calibration, gate};
    api_test::LongAsEndpoint served{endpoint};

    // uses-cert: stamp GOLD ADAC-7710-5356-1793
    boot::HttpResponse post(const std::string& body)
    {
        return served.handle(requestOf(HttpMethod::Post, body));
    }
};

}  // namespace

// uses-cert: stamp GOLD E0CD-5487-7DB9-2985
TEST(CrystalMeasure, OneStationKeepsTheListeningUnlessTold)
{
    const auto read = api::parseCrystalMeasure(kBody);

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->first, Frequency<kHz>{api_test::kStationKhz});
    EXPECT_FALSE(read->second.has_value());
    EXPECT_EQ(read->policy, api::ListeningPolicy::Keep);
}

// uses-cert: stamp GOLD CBF6-186E-D76C-9243
TEST(CrystalMeasure, ASecondStationAndTheInterruptionAreRead)
{
    const auto read = api::parseCrystalMeasure(
        R"({"frequency_khz":98400,"second_frequency_khz":101500,)"
        R"("interrupt":true})");

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->second, Frequency<kHz>{api_test::kAlternateKhz});
    EXPECT_EQ(read->policy, api::ListeningPolicy::Interrupt);
}

// uses-cert: stamp GOLD D277-6E30-8DB7-93F4
TEST(CrystalMeasure, ABadBodyNeverReachesThePort)
{
    Rig rig;
    for (const char* body :
         {"", "{}", R"({"frequency_khz":"98400"})",
          R"({"frequency_khz":1})",
          R"({"frequency_khz":98400,"second_frequency_khz":1})",
          R"({"frequency_khz":98400,"interrupt":1})"}) {
        const auto response = rig.post(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"invalid_json"})") << body;
    }
    EXPECT_TRUE(rig.calibration.measures.requests.empty());
}

// uses-cert: stamp GOLD B31F-6313-7382-8FA5
TEST(CrystalMeasure, TheProposalIsAnsweredWithinThirtySeconds)
{
    Rig rig;
    rig.calibration.proposal.offset =
        core::Deviation<core::ppm>{api_test::kOffsetPpm};
    rig.calibration.proposal.stations = api::StationCount::Two;
    rig.calibration.proposal.restore = api::RestoreOutcome::Restored;

    const auto response = rig.post(kBody);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"status":"measured","freqoff_ppm":-13,"stations":2,)"
              R"("unchanged":true,"restore":"ok","ibias":72,"ctun":5,)"
              R"("xtal_freq_hz":19199750})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::RadioCalibrate);
    EXPECT_EQ(rig.calibration.measures.deadlines,
              std::vector{api::kXtalMeasureDeadline});
    EXPECT_TRUE(rig.calibration.saved.empty());
}

// uses-cert: stamp GOLD C53F-5B13-A4FA-FB31
TEST(CrystalMeasure, EveryRestoreOutcomeHasItsWord)
{
    constexpr std::array words{R"("restore":"ok")", R"("restore":"failed")",
                               R"("restore":"none")"};
    for (std::size_t outcome = 0; outcome < words.size(); ++outcome) {
        api::CrystalProposalView proposal{
            .change = api::ProposalChange::Changed,
            .proposed = api_test::proposedChange()};
        proposal.restore = static_cast<api::RestoreOutcome>(outcome);

        const std::string body = api::serializeCrystalProposal(proposal);

        EXPECT_NE(body.find(words[outcome]), std::string::npos) << body;
        EXPECT_NE(body.find(R"("unchanged":false)"), std::string::npos);
    }
}

// uses-cert: stamp GOLD 66CA-90AB-7C14-3AE8
TEST(CrystalMeasure, EveryFailureHasItsStatusAndReason)
{
    Rig rig;
    for (const Answer& expected : kAnswers) {
        rig.calibration.crystalFailure = expected.failure;

        const auto response = rig.post(kBody);

        EXPECT_EQ(response.status, expected.status) << expected.reason;
        EXPECT_EQ(response.body,
                  std::string(R"({"status":"error","reason":")") +
                      expected.reason + R"("})");
    }
}

// uses-cert: stamp GOLD BD94-BF67-5C8C-56DB
TEST(CrystalMeasure, ARefusedCommandOrMethodNeverReachesThePort)
{
    Rig rig;
    api_test::expectNotServed(rig.served, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.post(kBody));
    EXPECT_TRUE(rig.calibration.measures.requests.empty());
}
