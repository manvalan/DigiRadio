// uses-cert: stamp-file GOLD E451-48C3-3C38-0AE0
/// @file
/// GET and POST /api/tuner/spectrum: the bodies and the answers.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/spectrum_codec.hpp"
#include "api/spectrum_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_spectrum.hpp"
#include "radio_test_constants.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using commands::CommandId;
using core::Frequency;
using core::kHz;

constexpr char kFm[] = R"({"band":"fm"})";

/// A port failure and the answer of the route.
// uses-cert: stamp GOLD CF97-B22C-6F9D-3939
struct Answer {
    api::PortFailure failure;
    HttpStatus status;
    const char* body;
};

constexpr auto kStartFailures = std::to_array<Answer>({
    {api::PortFailure::Busy, HttpStatus::Conflict, R"({"error":"busy"})"},
    {api::PortFailure::Rejected, HttpStatus::InternalError,
     R"({"error":"no_resource"})"},
    {api::PortFailure::AnalogOff, HttpStatus::ServiceUnavailable,
     R"({"error":"analog_off"})"},
    {api::PortFailure::Unavailable, HttpStatus::ServiceUnavailable,
     R"({"error":"unavailable"})"},
});

/// The fake and the endpoint over it.
// uses-cert: stamp GOLD 5BAB-9B84-2BC5-525A
struct Rig {
    api_test::FakeSpectrum sweep;
    api_test::FakeCommandGate gate;
    api::SpectrumEndpoint endpoint{sweep, gate};

    // uses-cert: stamp GOLD C910-9ED1-1CBE-16F9
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD 61C5-5117-49E6-4F80
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

// uses-cert: stamp GOLD 909E-21D9-667E-7EF2
api::SpectrumPoint dabPoint()
{
    return {Frequency<kHz>{api_test::kEnsembleKhz},
            "12C",
            core::Level<core::dBuV>{api_test::kStationRssi},
            core::Level<core::dB>{api_test::kStationSnr},
            core::Level<core::dB>{api_test::kCnr},
            core::Ratio<core::percent>{api_test::kScore}};
}

}  // namespace

// uses-cert: stamp GOLD 3947-831C-A769-B241
TEST(SpectrumCodec, TheRequestNamesTheBand)
{
    const auto fm = api::parseSpectrumRequest(kFm);
    const auto dab = api::parseSpectrumRequest(R"({"band":"dab"})");

    ASSERT_TRUE(fm.has_value());
    ASSERT_TRUE(dab.has_value());
    EXPECT_EQ(*fm, api::TunerBand::Fm);
    EXPECT_EQ(*dab, api::TunerBand::Dab);
}

// uses-cert: stamp GOLD C8AB-0AD5-B40E-0947
TEST(SpectrumCodec, ARequestWithoutAKnownBandIsRefused)
{
    for (const char* body :
         {"", "{}", "fm", R"({"band":1})", R"({"band":"am"})"}) {
        const std::string text{body};

        EXPECT_FALSE(api::parseSpectrumRequest(text).has_value()) << body;
    }
}

// uses-cert: stamp GOLD 1F9C-29CD-04B2-4CA4
TEST(SpectrumCodec, AnIdleSweepHasNoPoints)
{
    EXPECT_EQ(api::serializeSpectrum(api::SpectrumView{}),
              R"({"state":"idle","band":"fm","progress":0,"points":[]})");
}

// uses-cert: stamp GOLD 3EDD-9E14-8DF6-B0DF
TEST(SpectrumCodec, APointCarriesOnlyWhatWasMeasured)
{
    const api::SpectrumView sweep{
        api::SpectrumState::Running,
        api::TunerBand::Dab,
        core::Ratio<core::percent>{api_test::kProgress},
        {dabPoint(), api::SpectrumPoint{
                         .frequency = Frequency<kHz>{api_test::kStationKhz}}}};

    EXPECT_EQ(api::serializeSpectrum(sweep),
              R"({"state":"running","band":"dab","progress":40,"points":[)"
              R"({"freq_khz":223936,"channel":"12C","rssi_dbuv":34,)"
              R"("snr_db":21,"cnr_db":12,"fic_quality":80},)"
              R"({"freq_khz":98400}]})");
}

// uses-cert: stamp GOLD 3A4F-AFC3-D4C0-6C6D
TEST(SpectrumCodec, EveryStateHasItsLegacyWord)
{
    constexpr std::array words{"idle", "running", "done", "failed"};
    for (std::size_t state = 0; state < words.size(); ++state) {
        api::SpectrumView sweep;
        sweep.state = static_cast<api::SpectrumState>(state);

        const std::string body = api::serializeSpectrum(sweep);

        EXPECT_NE(body.find(words[state]), std::string::npos) << body;
    }
}

// uses-cert: stamp GOLD D03D-E371-388A-C112
TEST(SpectrumEndpoint, AGetReadsTheSweepAndStartsNothing)
{
    Rig rig;

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeSpectrum(rig.sweep.view));
    EXPECT_EQ(rig.gate.asked, CommandId::RadioRead);
    EXPECT_TRUE(rig.sweep.started.empty());
}

// uses-cert: stamp GOLD 68D6-731A-225F-0B82
TEST(SpectrumEndpoint, APostStartsTheSweepAndAnswersAccepted)
{
    Rig rig;

    const auto response = rig.post(kFm);

    EXPECT_EQ(response.status, HttpStatus::Accepted);
    EXPECT_EQ(response.body, R"({"status":"started"})");
    EXPECT_EQ(rig.gate.asked, CommandId::RadioControl);
    EXPECT_EQ(rig.sweep.started,
              std::vector<api::TunerBand>{api::TunerBand::Fm});
}

// uses-cert: stamp GOLD EED4-5090-E7EB-BDBD
TEST(SpectrumEndpoint, ARefusedBodyStartsNothing)
{
    Rig rig;

    const auto empty = rig.post("");
    const auto unknown = rig.post(R"({"band":"am"})");

    EXPECT_EQ(empty.status, HttpStatus::BadRequest);
    EXPECT_EQ(empty.body, R"({"error":"empty_body"})");
    EXPECT_EQ(unknown.status, HttpStatus::BadRequest);
    EXPECT_EQ(unknown.body, R"({"error":"invalid_band"})");
    EXPECT_TRUE(rig.sweep.started.empty());
}

// uses-cert: stamp GOLD A22B-80B1-A7A2-A641
TEST(SpectrumEndpoint, AFailureAnswersAsTheLegacyFirmware)
{
    Rig rig;
    for (const Answer& expected : kStartFailures) {
        rig.sweep.failure = expected.failure;

        const auto response = rig.post(kFm);

        EXPECT_EQ(response.status, expected.status) << expected.body;
        EXPECT_EQ(response.body, expected.body);
    }
}

// uses-cert: stamp GOLD 33AB-5181-3DAF-34A3
TEST(SpectrumEndpoint, AFailedReadKeepsTheLegacyBody)
{
    Rig rig;
    rig.sweep.failure = api::PortFailure::AnalogOff;

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::ServiceUnavailable);
    EXPECT_EQ(response.body, R"({"error":"analog_off"})");
}

// uses-cert: stamp GOLD 9F96-E9D4-E5A7-6DD6
TEST(SpectrumEndpoint, ARefusedCommandOrMethodNeverReachesThePort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Put);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.post(kFm));
    EXPECT_EQ(rig.sweep.reads, 0U);
    EXPECT_TRUE(rig.sweep.started.empty());
}
