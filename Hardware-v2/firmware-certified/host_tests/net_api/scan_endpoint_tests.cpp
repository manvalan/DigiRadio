// uses-cert: stamp-file GOLD 9725-2849-45F8-779B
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
// uses-cert: stamp GOLD CFCB-20C5-9885-3817
struct Rig {
    api_test::FakeRadioScan port;
    api_test::FakeCommandGate gate;
    api::StationScanEndpoint station{port, gate};
    api::BandScanEndpoint band{port, gate};
    api_test::LongAsEndpoint search{station};
    api_test::LongAsEndpoint sweep{band};
};

// uses-cert: stamp GOLD B2FD-964B-CA4E-0FA7
boot::HttpResponse post(boot::IEndpoint& endpoint, const std::string& body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

}  // namespace

// uses-cert: stamp GOLD F493-F608-4381-C93B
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

// uses-cert: stamp GOLD FAEB-05AF-5F30-D8FE
TEST(ScanEndpoint, ABandScanOfTheAppRunsOverFmWithinItsDeadline)
{
    Rig rig;

    const auto response = post(rig.sweep, "{}");

    EXPECT_EQ(response.body, R"({"stations":[],"complete":true})");
    ASSERT_EQ(rig.port.calls.bands.size(), 1U);
    EXPECT_EQ(rig.port.calls.bands.front(), api::TunerBand::Fm);
    EXPECT_EQ(rig.port.calls.deadlines.front(), api::kBandScanDeadline);
}

// uses-cert: stamp GOLD 0902-F148-AB60-EFAD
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

// uses-cert: stamp GOLD 3C51-6C6F-B1CB-3CEC
TEST(ScanEndpoint, ABandScanBodyThatIsNoObjectIsInvalidJson)
{
    Rig rig;

    const auto response = post(rig.sweep, "fm");

    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.port.calls.bands.empty());
}

// uses-cert: stamp GOLD E774-B130-C0F0-B9B4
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

// uses-cert: stamp GOLD 1435-2844-EB1F-3370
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
