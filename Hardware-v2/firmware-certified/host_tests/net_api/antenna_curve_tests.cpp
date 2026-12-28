// uses-cert: stamp-file GOLD A4BB-8DA1-2B44-C74D
/// @file
/// The routes of the antenna curve: the bodies, the gates and the answers.

#include <gtest/gtest.h>

#include <array>
#include <iostream>
#include <string>

#include "api/antenna_curve_routes.hpp"
#include "api/calibration_job_endpoints.hpp"
#include "api/curve_codec.hpp"
#include "api/curve_constants.hpp"
#include "curve_endpoint_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_antenna_curve.hpp"
#include "roaming_fakes.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using commands::CommandId;

/// The fake port and the four endpoints over it.
// uses-cert: stamp GOLD E275-0309-4336-E538
struct Rig {
    api_test::FakeAntennaCurve port;
    api_test::FakeCommandGate gate;
    roam_test::FakeOta update;
    api::AntennaCurveEndpoints routes{port, {gate, update}};

    /// A GET of the curve.
    // uses-cert: stamp GOLD F2AF-7803-98FA-0A4F
    boot::HttpResponse get()
    {
        return routes.job.handle(requestOf(HttpMethod::Get));
    }

    /// A POST of the curve with the body.
    // uses-cert: stamp GOLD 4430-A734-57DD-AFC2
    boot::HttpResponse post(const std::string& body)
    {
        return routes.job.handle(requestOf(HttpMethod::Post, body));
    }

    /// A POST to a command route.
    // uses-cert: stamp GOLD C3B9-E899-DAA1-F96E
    static boot::HttpResponse post(boot::IEndpoint& route)
    {
        return route.handle(requestOf(HttpMethod::Post));
    }

    /// The three command routes.
    // uses-cert: stamp GOLD 154C-616A-43F6-D1FF
    auto commands()
    {
        return std::to_array<boot::IEndpoint*>(
            {&routes.cancel, &routes.apply, &routes.factory});
    }
};

/// A failure of the port and the answer of the route.
// uses-cert: stamp GOLD 276A-3602-1C35-4E92
struct Refusal {
    api::JobFailure failure;
    HttpStatus status;
    const char* reason;
};

constexpr auto kStartRefusals = std::to_array<Refusal>({
    {api::JobFailure::UnknownChannel, HttpStatus::BadRequest,
     "unknown_channel"},
    {api::JobFailure::AnalogOff, HttpStatus::Conflict, "analog_off"},
    {api::JobFailure::Busy, HttpStatus::Conflict, "busy"},
    {api::JobFailure::Unavailable, HttpStatus::ServiceUnavailable,
     "unavailable"},
});

/// The factory line in use.
// uses-cert: stamp GOLD 5424-3AB0-DAB7-1391
api::VaractorInUseView factoryInUse()
{
    return {api_test::kFactoryLine, api::VaractorOriginView::Factory};
}

/// A curve that ended with a proposal.
// uses-cert: stamp GOLD 67AC-89CD-B3F3-E951
api::CurveJobView doneCurve()
{
    return {.state = api::CurveJobState::Done,
            .progress = core::Ratio<core::percent>{api_test::kAllDone},
            .points = {{"6D", api_test::kPointCap, api_test::kPointRssi}},
            .proposal = api::CurveProposalView{api_test::kSavedLine,
                                               {{"6D", api_test::kBestCap}},
                                               api::CurveKindView::Line},
            .inUse = factoryInUse()};
}

/// The widest answer a curve can give.
// uses-cert: stamp GOLD AB25-64E2-9D15-E1EF
api::CurveJobView worstCurve()
{
    api::CurveJobView curve{.state = api::CurveJobState::Cancelled,
                            .progress = core::Ratio<core::percent>{
                                api_test::kAllDone}};
    const api::VaractorCodesView widest{api_test::kWidestCode,
                                        api_test::kWidestCode};
    api::CurveProposalView proposal{widest, {}, api::CurveKindView::Offset};
    for (std::size_t each = 0; each < api_test::kWorstChannels; ++each) {
        proposal.best.push_back({"10D", api_test::kWidestCap});
        for (std::size_t point = 0;
             point < api_test::kWorstPointsPerChannel; ++point) {
            curve.points.push_back(
                {"10D", api_test::kWidestCap, api_test::kWidestRssi});
        }
    }
    curve.proposal = proposal;
    curve.error = api::CurveError::TooFewChannels;
    curve.inUse = {widest, api::VaractorOriginView::Factory};
    return curve;
}

}  // namespace

// uses-cert: stamp GOLD 5D5E-695B-A15F-25C3
TEST(CurveCodec, NoChannelsAsksForTheDefaultOnes)
{
    for (const char* body : {"", "{}"}) {
        const auto channels = api::parseCurveRequest(body);

        ASSERT_TRUE(channels.has_value()) << body;
        EXPECT_TRUE(channels->names.empty()) << body;
    }
}

// uses-cert: stamp GOLD 57BC-9CAB-D7E3-D9ED
TEST(CurveCodec, TheRequestNamesTheChannels)
{
    const auto channels =
        api::parseCurveRequest(R"({"channels":["6D","12A"]})");

    ASSERT_TRUE(channels.has_value());
    EXPECT_EQ(channels->names, (std::vector<std::string>{"6D", "12A"}));
}

// uses-cert: stamp GOLD F08A-23F6-5867-0E6A
TEST(CurveCodec, AListItCannotReadIsRefused)
{
    for (const char* body :
         {"6D", R"({"channels":"6D"})", R"({"channels":[]})",
          R"({"channels":[6]})",
          R"({"channels":["5A","5B","5C","5D","6A","6B","6C"]})"}) {
        EXPECT_FALSE(api::parseCurveRequest(body).has_value()) << body;
    }
}

// uses-cert: stamp GOLD 741E-6E30-9C48-C3D3
TEST(CurveCodec, AnIdleCurveStillTellsTheLineInUse)
{
    api::CurveJobView idle;
    idle.inUse = factoryInUse();

    EXPECT_EQ(api::serializeCurve(idle),
              R"({"state":"idle","progress":0,"points":[],)"
              R"("in_use":{"varm":-1879,"varb":454,"origin":"factory"}})");
}

// uses-cert: stamp GOLD 935A-8486-BA4D-E6CF
TEST(CurveCodec, AnEndedCurveCarriesItsProposal)
{
    EXPECT_EQ(api::serializeCurve(doneCurve()),
              R"({"state":"done","progress":100,"points":[)"
              R"({"channel":"6D","antcap":13,"rssi":41.5}],)"
              R"("proposal":{"varm":-1500,"varb":380,"kind":"line",)"
              R"("best":[{"channel":"6D","antcap":12}]},)"
              R"("in_use":{"varm":-1879,"varb":454,"origin":"factory"}})");
}

/// Q11i: channels too close for a slope propose an offset, and say so.
// uses-cert: stamp GOLD 9AAD-92E5-0ACD-6D23
TEST(CurveCodec, AnOffsetSaysItsKind)
{
    api::CurveJobView curve = doneCurve();
    curve.proposal->kind = api::CurveKindView::Offset;

    EXPECT_NE(api::serializeCurve(curve).find(
                  R"("varm":-1500,"varb":380,"kind":"offset","best":)"),
              std::string::npos);
}

// uses-cert: stamp GOLD A5B9-0E64-A252-0D5E
TEST(CurveCodec, AFailedCurveCarriesItsReason)
{
    api::CurveJobView failed{.state = api::CurveJobState::Failed,
                             .error = api::CurveError::Radio,
                             .inUse = factoryInUse()};

    EXPECT_NE(api::serializeCurve(failed).find(
                  R"("state":"failed","progress":0,"points":[],)"
                  R"("error":"radio")"),
              std::string::npos);
}

/// Condition 4 of the plan: the widest answer fits its budget.
// uses-cert: stamp GOLD EBDB-F89A-1D75-0F1B
TEST(CurveCodec, TheWorstAnswerFitsItsBudget)
{
    const std::string body = api::serializeCurve(worstCurve());

    std::cout << "worst curve answer: " << body.size() << " of "
              << api::kCurveReplyMaxBytes.value() << " bytes\n";
    EXPECT_LE(body.size(), api::kCurveReplyMaxBytes.value());
}

// uses-cert: stamp GOLD 1F7D-A669-0246-B2EF
TEST(CurveEndpoint, AGetReadsTheCurveWithTheReadGate)
{
    Rig rig;
    rig.port.view = doneCurve();

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeCurve(doneCurve()));
    EXPECT_EQ(rig.gate.asked, CommandId::RadioRead);
    EXPECT_FALSE(rig.port.written());
}

// uses-cert: stamp GOLD 5193-DDE2-3661-DDC9
TEST(CurveEndpoint, APostStartsTheChannelsAndAnswersAccepted)
{
    Rig rig;

    const auto response = rig.post(R"({"channels":["10C","12A"]})");

    EXPECT_EQ(response.status, HttpStatus::Accepted);
    EXPECT_EQ(response.body, R"({"status":"started"})");
    EXPECT_EQ(rig.gate.asked, CommandId::RadioCalibrate);
    ASSERT_EQ(rig.port.started.size(), 1U);
    EXPECT_EQ(rig.port.started[0].names,
              (std::vector<std::string>{"10C", "12A"}));
}

// uses-cert: stamp GOLD C3F3-25E2-68AA-E1A4
TEST(CurveEndpoint, ABodyItCannotReadStartsNothing)
{
    Rig rig;

    const auto response = rig.post(R"({"channels":[]})");

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_FALSE(rig.port.written());
}

// uses-cert: stamp GOLD 0126-2331-C20A-7C29
TEST(CurveEndpoint, TheRefusalsOfThePortHaveTheirAnswers)
{
    for (const Refusal& each : kStartRefusals) {
        Rig rig;
        rig.port.failure = each.failure;

        const auto response = rig.post("");

        EXPECT_EQ(response.status, each.status) << each.reason;
        EXPECT_EQ(response.body,
                  std::string(R"({"status":"error","reason":")") +
                      each.reason + R"("})");
    }
}

// uses-cert: stamp GOLD 15DE-29FD-9ECB-CBC5
TEST(CurveEndpoint, DuringAnUpdateEveryWriteIsForbidden)
{
    Rig rig;
    rig.port.view = doneCurve();
    rig.update.startUpdate();

    api_test::expectForbidden(rig.post(""));
    for (boot::IEndpoint* route : rig.commands()) {
        api_test::expectForbidden(Rig::post(*route));
    }

    EXPECT_FALSE(rig.port.written());
    EXPECT_EQ(rig.get().status, HttpStatus::Ok);
}

// uses-cert: stamp GOLD 8C28-49D4-F303-D8FD
TEST(CurveEndpoint, ARefusedCommandNeverReachesThePort)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.post(""));
    api_test::expectForbidden(rig.get());
    for (boot::IEndpoint* route : rig.commands()) {
        api_test::expectForbidden(Rig::post(*route));
    }

    EXPECT_FALSE(rig.port.written());
}

// uses-cert: stamp GOLD 8E5A-6B8D-6F2E-BC87
TEST(CurveEndpoint, ACommandIsOnlyAPost)
{
    Rig rig;

    for (boot::IEndpoint* route : rig.commands()) {
        api_test::expectNotServed(*route, HttpMethod::Get);
    }

    EXPECT_FALSE(rig.port.written());
}

// uses-cert: stamp GOLD 399F-C99B-AB87-F19E
TEST(CurveCommand, ACancelAnswersCancelled)
{
    Rig rig;

    const auto response = Rig::post(rig.routes.cancel);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"cancelled"})");
    EXPECT_EQ(rig.port.count(api_test::CurveCall::Cancel), 1U);
}

// uses-cert: stamp GOLD 12DD-7B7C-CFD2-139B
TEST(CurveCommand, ApplyAndFactoryAnswerTheLineInUse)
{
    Rig rig;

    const auto applied = Rig::post(rig.routes.apply);
    const auto erased = Rig::post(rig.routes.factory);

    EXPECT_EQ(applied.body, R"({"varm":-1500,"varb":380,"origin":"nvs"})");
    EXPECT_EQ(erased.body, R"({"varm":-1879,"varb":454,"origin":"factory"})");
    EXPECT_EQ(rig.port.count(api_test::CurveCall::Apply), 1U);
    EXPECT_EQ(rig.port.count(api_test::CurveCall::Factory), 1U);
}

// uses-cert: stamp GOLD 0862-C566-5760-F4AE
TEST(CurveCommand, AnApplyWithoutAProposalIsAConflict)
{
    Rig rig;
    rig.port.failure = api::JobFailure::NotMeasured;

    const auto response = Rig::post(rig.routes.apply);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"not_measured"})");
}
