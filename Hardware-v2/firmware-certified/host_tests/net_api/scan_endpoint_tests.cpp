// uses-cert: stamp-file GOLD DE12-5553-32B2-3D80
/// @file
/// POST /api/tuner/scan and /api/tuner/scan/full.

#include <gtest/gtest.h>

#include <string>

#include "api/long_constants.hpp"
#include "api/scan_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_radio_scan.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using commands::CommandId;

/// The fake and the two endpoints over it.
// uses-cert: stamp GOLD 1C57-BA09-F870-338F
struct Rig {
    api_test::FakeRadioScan port;
    api_test::FakeCommandGate gate;
    api::StationScanEndpoint station{port, gate};
    api::BandScanEndpoint band{port, gate};
    api_test::LongAsEndpoint search{station};
    api_test::LongAsEndpoint sweep{band};
};

// uses-cert: stamp GOLD 6EBE-E2AF-F271-9D5F
boot::HttpResponse post(boot::IEndpoint& endpoint, const std::string& body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

}  // namespace

// uses-cert: stamp GOLD 7290-9E17-F623-A8AF
TEST(ScanEndpoint, ASearchRunsWithinItsDeadlineAndAnswersTheOutcome)
{
    Rig rig;

    const auto response = post(rig.search, R"({"band":"dab"})");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"status":"not_found","band":"fm","steps":0})");
    EXPECT_EQ(rig.gate.asked, CommandId::RadioControl);
    ASSERT_EQ(rig.port.calls.deadlines.size(), 1U);
    EXPECT_EQ(rig.port.calls.deadlines.front(), api::kStationScanDeadline);
    EXPECT_EQ(rig.port.calls.searches.front().band, api::TunerBand::Dab);
}

// uses-cert: stamp GOLD C094-EC00-8121-554E
TEST(ScanEndpoint, ABandScanOfTheAppRunsOverFmWithinItsDeadline)
{
    Rig rig;

    const auto response = post(rig.sweep, "{}");

    EXPECT_EQ(response.body, R"({"stations":[],"complete":true})");
    ASSERT_EQ(rig.port.calls.bands.size(), 1U);
    EXPECT_EQ(rig.port.calls.bands.front(), api::TunerBand::Fm);
    EXPECT_EQ(rig.port.calls.deadlines.front(), api::kBandScanDeadline);
}

// uses-cert: stamp GOLD D03C-911F-3FF4-EC6D
TEST(ScanEndpoint, ARefusedBodyIsStoppedBeforeTheWorker)
{
    Rig rig;

    const auto search = rig.station.refusal(
        requestOf(HttpMethod::Post, "{}"));
    const auto sweep = rig.band.refusal(
        requestOf(HttpMethod::Post, R"({"band":"am"})"));

    ASSERT_TRUE(search.has_value());
    ASSERT_TRUE(sweep.has_value());
    EXPECT_EQ(search->body,
              R"({"status":"error","reason":"missing_field"})");
    EXPECT_EQ(sweep->status, HttpStatus::BadRequest);
    EXPECT_EQ(sweep->body,
              R"({"status":"error","reason":"invalid_band"})");
}

// uses-cert: stamp GOLD 8AFD-9D6A-400F-185E
TEST(ScanEndpoint, ABandScanBodyThatIsNoObjectIsInvalidJson)
{
    Rig rig;

    const auto response = post(rig.sweep, "fm");

    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.port.calls.bands.empty());
}

// uses-cert: stamp GOLD 674E-652B-F45D-DEF0
TEST(ScanEndpoint, APortFailureAnswersAsTheTunerCommands)
{
    Rig rig;
    for (const api::PortFailure failure : api_test::kAllFailures) {
        rig.port.failure = failure;

        api_test::expectFailure(post(rig.search, R"({"band":"fm"})"),
                                api::PortDomain::Tuner, failure);
        api_test::expectFailure(post(rig.sweep, ""),
                                api::PortDomain::Tuner, failure);
    }
}

// uses-cert: stamp GOLD 1C2C-3C4E-58F3-2039
TEST(ScanEndpoint, ARefusedCommandOrMethodNeverReachesThePort)
{
    Rig rig;
    api_test::expectNotServed(rig.search, HttpMethod::Get);
    api_test::expectNotServed(rig.sweep, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(rig.search, R"({"band":"fm"})"));
    api_test::expectForbidden(post(rig.sweep, "{}"));
    EXPECT_TRUE(rig.port.calls.deadlines.empty());
}

/// R-SAVE of scansione-completa-correzione.md: the band scan saves nothing.
/// Its list lives in the ScanBox of the radio, in RAM, until the next scan,
/// and only goes to the app in this answer: the endpoint and its port have
/// no way to the saved stations. A partial empty scan is answered as such,
/// with nothing for the app to mistake for a whole list.
// uses-cert: stamp GOLD 210B-A02D-3B91-343D
TEST(ScanEndpoint, APartialEmptyBandScanIsAnsweredAsIncomplete)
{
    Rig rig;
    rig.port.found.completeness = api::ScanCompleteness::Incomplete;

    const auto response = post(rig.sweep, "{}");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"stations":[],"complete":false})");
}
