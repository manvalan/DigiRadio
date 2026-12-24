// uses-cert: stamp-file GOLD CCFA-D2D7-A687-A975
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
// uses-cert: stamp GOLD 6EB9-6C62-829B-A848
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
// uses-cert: stamp GOLD 467A-6E54-3CBC-A07B
struct Rig {
    api_test::FakeSpectrum sweep;
    api_test::FakeCommandGate gate;
    api::SpectrumEndpoint endpoint{sweep, gate};

    // uses-cert: stamp GOLD FEAE-D393-B1A1-12F5
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD 5B34-CF57-91D3-086E
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

// uses-cert: stamp GOLD D8BE-2F5B-5C09-7CD5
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

// uses-cert: stamp GOLD 6896-58B4-AB43-9DF2
TEST(SpectrumCodec, TheRequestNamesTheBand)
{
    const auto fm = api::parseSpectrumRequest(kFm);
    const auto dab = api::parseSpectrumRequest(R"({"band":"dab"})");

    ASSERT_TRUE(fm.has_value());
    ASSERT_TRUE(dab.has_value());
    EXPECT_EQ(*fm, api::TunerBand::Fm);
    EXPECT_EQ(*dab, api::TunerBand::Dab);
}

// uses-cert: stamp GOLD FD11-1FBA-AC0E-C74A
TEST(SpectrumCodec, ARequestWithoutAKnownBandIsRefused)
{
    for (const char* body :
         {"", "{}", "fm", R"({"band":1})", R"({"band":"am"})"}) {
        const std::string text{body};

        EXPECT_FALSE(api::parseSpectrumRequest(text).has_value()) << body;
    }
}

// uses-cert: stamp GOLD ECDF-EFAC-7C5F-982E
TEST(SpectrumCodec, AnIdleSweepHasNoPoints)
{
    EXPECT_EQ(api::serializeSpectrum(api::SpectrumView{}),
              R"({"state":"idle","band":"fm","progress":0,"points":[]})");
}

// uses-cert: stamp GOLD 879F-9275-4AD5-A825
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

// uses-cert: stamp GOLD 2B22-8F39-50C0-DB20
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

// uses-cert: stamp GOLD CE49-5934-C025-1E20
TEST(SpectrumEndpoint, AGetReadsTheSweepAndStartsNothing)
{
    Rig rig;

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeSpectrum(rig.sweep.view));
    EXPECT_EQ(rig.gate.asked, CommandId::RadioRead);
    EXPECT_TRUE(rig.sweep.started.empty());
}

// uses-cert: stamp GOLD 1D3C-F3A6-BD3A-8CC4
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

// uses-cert: stamp GOLD C0CE-73C1-BABD-4147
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

// uses-cert: stamp GOLD 59FD-F38D-2BAD-E95D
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

// uses-cert: stamp GOLD 6B72-FE34-2740-6163
TEST(SpectrumEndpoint, AFailedReadKeepsTheLegacyBody)
{
    Rig rig;
    rig.sweep.failure = api::PortFailure::AnalogOff;

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::ServiceUnavailable);
    EXPECT_EQ(response.body, R"({"error":"analog_off"})");
}

// uses-cert: stamp GOLD 5F51-361D-9905-B818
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
