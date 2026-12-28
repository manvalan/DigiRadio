// uses-cert: stamp-file GOLD 9804-B428-7A08-D1C8
/// @file
/// The routes of the crystal job: the bodies, the gates and the answers.

#include <gtest/gtest.h>

#include <array>
#include <iostream>
#include <string>
#include <utility>

#include "api/crystal_job_codec.hpp"
#include "api/crystal_job_constants.hpp"
#include "api/crystal_job_routes.hpp"
#include "crystal_job_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_crystal_job.hpp"
#include "roaming_fakes.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using commands::CommandId;

/// The fake port and the three endpoints over it.
// uses-cert: stamp GOLD 5D3B-EB7C-30FE-50CA
struct Rig {
    api_test::FakeCrystalJob port;
    api_test::FakeCommandGate gate;
    roam_test::FakeOta update;
    api::CrystalJobEndpoints routes{port, {gate, update}};

    /// A GET of the job.
    // uses-cert: stamp GOLD D446-CE08-BDDE-6C8C
    boot::HttpResponse read()
    {
        return routes.job.handle(requestOf(HttpMethod::Get));
    }

    /// A POST of the job with the body.
    // uses-cert: stamp GOLD 0055-D1D8-2351-2ACF
    boot::HttpResponse ask(const std::string& body)
    {
        return routes.job.handle(requestOf(HttpMethod::Post, body));
    }

    /// A POST to a command route.
    // uses-cert: stamp GOLD B4E2-1C1A-5294-C481
    static boot::HttpResponse command(boot::IEndpoint& route)
    {
        return route.handle(requestOf(HttpMethod::Post));
    }
};

/// A job that ended with a proposal.
// uses-cert: stamp GOLD 4F99-7B0F-60D3-250D
api::CrystalJobView doneJob()
{
    return {.state = api::CrystalJobState::Done,
            .progress = core::Ratio<core::percent>{api_test::kJobDone},
            .points = {{api_test::kTriedCtun,
                        core::Deviation<core::ppm>{api_test::kTriedPpm}}},
            .proposal =
                api::CrystalProposalView{
                    .offset = core::Deviation<core::ppm>{api_test::kOffsetPpm},
                    .stations = api::StationCount::Two,
                    .change = api::ProposalChange::Changed,
                    .proposed = api_test::proposedChange()},
            .inUse = api_test::eepromInUse()};
}

/// The widest answer a job can give.
// uses-cert: stamp GOLD 9BE2-7BB5-B527-3924
api::CrystalJobView worstJob()
{
    const core::Deviation<core::ppm> widest{api_test::kWidestPpm};
    api::CrystalJobView job = doneJob();
    job.state = api::CrystalJobState::Cancelled;
    job.points.clear();
    for (std::size_t each = 0; each < api_test::kWorstTrials; ++each) {
        job.points.push_back({api_test::kWidestCtun, widest});
    }
    job.proposal->offset = widest;
    job.error = api::CrystalJobError::StationsDisagree;
    return job;
}

}  // namespace

// uses-cert: stamp GOLD 8854-D2D6-C658-FED9
TEST(CrystalJobCodec, TheRequestNamesTheStationsAndThePolicy)
{
    const auto request = api::parseCrystalJobRequest(
        R"({"station":98100,"second":105100,"trim":"keep"})");

    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->station.value(), api_test::kJobStation);
    ASSERT_TRUE(request->second.has_value());
    EXPECT_EQ(request->second->value(), api_test::kJobSecond);
    EXPECT_EQ(request->trim, api::TrimPolicy::Keep);
}

// uses-cert: stamp GOLD F953-7570-B1C9-4662
TEST(CrystalJobCodec, WithoutPolicyTheJobSearchesOnOneStation)
{
    const auto request = api::parseCrystalJobRequest(R"({"station":98100})");

    ASSERT_TRUE(request.has_value());
    EXPECT_FALSE(request->second.has_value());
    EXPECT_EQ(request->trim, api::TrimPolicy::Search);
    EXPECT_EQ(api::parseCrystalJobRequest(
                  R"({"station":98100,"trim":"search"})")
                  ->trim,
              api::TrimPolicy::Search);
}

// uses-cert: stamp GOLD 357F-71CC-2F8A-6F95
TEST(CrystalJobCodec, ABodyItCannotReadIsRefused)
{
    for (const char* body :
         {"", "{}", R"({"second":98100})", R"({"station":"98100"})",
          R"({"station":50000})", R"({"station":98100,"second":120000})",
          R"({"station":98100,"trim":"fast"})",
          R"({"station":98100,"trim":1})"}) {
        EXPECT_FALSE(api::parseCrystalJobRequest(body).has_value()) << body;
    }
}

// uses-cert: stamp GOLD 329F-8C11-511F-31DF
TEST(CrystalJobCodec, AnIdleJobStillTellsTheValuesInUse)
{
    const api::CrystalJobView idle{.inUse = api_test::eepromInUse()};

    EXPECT_EQ(api::serializeCrystalJob(idle),
              R"({"state":"idle","progress":0,"points":[],)"
              R"("in_use":{"ibias":72,"ctun":5,"xtal_freq_hz":19199750,)"
              R"("origin":"eeprom"}})");
}

// uses-cert: stamp GOLD AD28-4C29-5DBB-DC23
TEST(CrystalJobCodec, AnEndedJobCarriesItsPointsAndProposal)
{
    EXPECT_EQ(api::serializeCrystalJob(doneJob()),
              R"({"state":"done","progress":100,)"
              R"("points":[{"ctun":4,"ppm":-6}],)"
              R"("proposal":{"ibias":72,"ctun":5,"xtal_freq_hz":19199750,)"
              R"("freqoff_ppm":-13,"stations":2,"unchanged":false},)"
              R"("in_use":{"ibias":72,"ctun":5,"xtal_freq_hz":19199750,)"
              R"("origin":"eeprom"}})");
}

// uses-cert: stamp GOLD 7E41-BBBA-DB40-234E
TEST(CrystalJobCodec, AStoppedJobCarriesItsReason)
{
    for (const auto& [error, word] :
         std::to_array<std::pair<api::CrystalJobError, const char*>>(
             {{api::CrystalJobError::Cancelled, "cancelled"},
              {api::CrystalJobError::OutOfLimits, "out_of_limits"},
              {api::CrystalJobError::Incomplete, "incomplete"}})) {
        const api::CrystalJobView stopped{
            .state = api::CrystalJobState::Failed,
            .error = error,
            .inUse = {api_test::proposedChange(),
                      api::CrystalOriginView::Factory}};

        const std::string body = api::serializeCrystalJob(stopped);

        EXPECT_NE(body.find(std::string(R"("error":")") + word + "\""),
                  std::string::npos)
            << word;
        EXPECT_NE(body.find(R"("origin":"factory")"), std::string::npos);
    }
}

/// Condition 4 of the plan: the widest answer fits its budget.
// uses-cert: stamp GOLD 6840-F3C4-88A1-7FA2
TEST(CrystalJobCodec, TheWorstAnswerFitsItsBudget)
{
    const std::string body = api::serializeCrystalJob(worstJob());

    std::cout << "worst crystal job answer: " << body.size() << " of "
              << api::kCrystalJobReplyMaxBytes.value() << " bytes\n";
    EXPECT_LE(body.size(), api::kCrystalJobReplyMaxBytes.value());
}

// uses-cert: stamp GOLD 5C31-699F-ECC6-1172
TEST(CrystalJobEndpoint, AGetReadsTheJobWithTheReadGate)
{
    Rig rig;
    rig.port.view = doneJob();

    const auto response = rig.read();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeCrystalJob(doneJob()));
    EXPECT_EQ(rig.gate.asked, CommandId::RadioRead);
    EXPECT_FALSE(rig.port.written());
}

// uses-cert: stamp GOLD E918-CDAB-4222-5F70
TEST(CrystalJobEndpoint, APostStartsTheJobAndAnswersAccepted)
{
    Rig rig;

    const auto response = rig.ask(R"({"station":98100,"second":105100})");

    EXPECT_EQ(response.status, HttpStatus::Accepted);
    EXPECT_EQ(response.body, R"({"status":"started"})");
    EXPECT_EQ(rig.gate.asked, CommandId::RadioCalibrate);
    ASSERT_EQ(rig.port.started.size(), 1U);
    EXPECT_EQ(rig.port.started[0].station.value(), api_test::kJobStation);
    EXPECT_EQ(rig.port.started[0].trim, api::TrimPolicy::Search);
}

namespace {

/// Verifica 1 on PR 368: a body that is not JSON is invalid_json, a
/// station that is missing missing_field, a value of another type or out
/// of its range invalid_input.
constexpr auto kBodyRefusals =
    std::to_array<std::pair<const char*, const char*>>(
        {{"", "invalid_json"},
         {"{", "invalid_json"},
         {"{}", "missing_field"},
         {R"({"second":98100})", "missing_field"},
         {R"({"station":"98100"})", "invalid_input"},
         {R"({"station":50000})", "invalid_input"},
         {R"({"station":98100,"second":120000})", "invalid_input"},
         {R"({"station":98100,"trim":"zz"})", "invalid_input"},
         {R"({"station":98100,"trim":1})", "invalid_input"}});

}  // namespace

/// Each body refused has its reason, all 400, and nothing starts.
// uses-cert: stamp GOLD F194-8787-3F1B-D557
TEST(CrystalJobEndpoint, EachBodyItRefusesHasItsReason)
{
    for (const auto& [body, reason] : kBodyRefusals) {
        Rig rig;

        const auto response = rig.ask(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  std::string(R"({"status":"error","reason":")") + reason +
                      R"("})")
            << body;
        EXPECT_FALSE(rig.port.written()) << body;
    }
}

// uses-cert: stamp GOLD 9C9B-8F9A-417A-B4E4
TEST(CrystalJobEndpoint, TheRefusalsOfThePortHaveTheirAnswers)
{
    for (const auto& [failure, reason] :
         std::to_array<std::pair<api::JobFailure, const char*>>(
             {{api::JobFailure::AnalogOff, "analog_off"},
              {api::JobFailure::Busy, "busy"}})) {
        Rig rig;
        rig.port.failure = failure;

        const auto response = rig.ask(R"({"station":98100})");

        EXPECT_EQ(response.status, HttpStatus::Conflict) << reason;
        EXPECT_EQ(response.body,
                  std::string(R"({"status":"error","reason":")") + reason +
                      R"("})");
    }
}

// uses-cert: stamp GOLD 7079-8140-12D3-6F0B
TEST(CrystalJobEndpoint, DuringAnUpdateEveryWriteIsForbidden)
{
    Rig rig;
    rig.update.startUpdate();

    api_test::expectForbidden(rig.ask(R"({"station":98100})"));
    api_test::expectForbidden(Rig::command(rig.routes.cancel));
    api_test::expectForbidden(Rig::command(rig.routes.factory));

    EXPECT_FALSE(rig.port.written());
    EXPECT_EQ(rig.read().status, HttpStatus::Ok);
}

// uses-cert: stamp GOLD B171-F2E7-482A-8B26
TEST(CrystalJobCommand, ACancelAnswersCancelled)
{
    Rig rig;

    const auto response = Rig::command(rig.routes.cancel);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"cancelled"})");
    EXPECT_EQ(rig.port.count(api_test::CrystalCall::Cancel), 1U);
    EXPECT_EQ(rig.port.count(api_test::CrystalCall::Factory), 0U);
}

// uses-cert: stamp GOLD 1936-6D30-EC49-2D55
TEST(CrystalJobCommand, TheFactoryAnswersTheValuesInUse)
{
    Rig rig;

    const auto response = Rig::command(rig.routes.factory);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"ibias":72,"ctun":5,"xtal_freq_hz":19199750,)"
              R"("origin":"eeprom"})");
    EXPECT_EQ(rig.port.count(api_test::CrystalCall::Factory), 1U);
    EXPECT_EQ(rig.port.count(api_test::CrystalCall::Cancel), 0U);
}

// uses-cert: stamp GOLD 9FD9-0844-73AC-BB02
TEST(CrystalJobCommand, AFactoryDuringAJobIsAConflict)
{
    Rig rig;
    rig.port.failure = api::JobFailure::Busy;

    const auto response = Rig::command(rig.routes.factory);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"busy"})");
}
