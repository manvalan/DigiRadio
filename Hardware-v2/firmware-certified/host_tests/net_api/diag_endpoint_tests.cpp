// uses-cert: stamp-file GOLD 1031-92C7-70D4-8DA2
/// @file
/// GET /api/diag.

#include <gtest/gtest.h>

#include "api/api_constants.hpp"
#include "api/diag_codec.hpp"
#include "api/diag_endpoint.hpp"
#include "diag_test_report.hpp"
#include "endpoint_test_support.hpp"
#include "fake_diag_source.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;

/// The fakes and the endpoint over them.
// uses-cert: stamp GOLD AF80-9CB1-35A5-7241
class DiagEndpointTest : public ::testing::Test {
protected:
    api_test::FakeDiagSource source;
    api_test::FakeCommandGate gate;
    api::DiagEndpoint endpoint{source, gate};

    /// The answer to a GET.
    // uses-cert: stamp GOLD 9733-807A-2069-3FF5
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    /// The answer when the port refuses the report.
    // uses-cert: stamp GOLD 158D-D95C-BD0F-2AEB
    void expectRejected()
    {
        api_test::expectFailure(get(), api::PortDomain::Diagnostics,
                                api::PortFailure::Rejected);
    }
};

/// GET asks the Diag command and answers the report of one run.
// uses-cert: stamp GOLD FDE2-75E9-731B-3673
TEST_F(DiagEndpointTest, GetAnswersTheReport)
{
    source.current.checks.push_back(
        api_test::check("a", api::CheckOutcome::MeasuredOk));

    const auto response = get();

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeDiag(source.current));
    EXPECT_EQ(gate.asked, commands::CommandId::Diag);
    EXPECT_EQ(source.runs.count, 1U);
}

/// A refused command never reaches the source.
// uses-cert: stamp GOLD 577C-6440-6BD4-F1DC
TEST_F(DiagEndpointTest, ARefusedCommandReadsNothing)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(get());
    EXPECT_EQ(source.runs.count, 0U);
}

/// POST and PUT are not served and read nothing.
// uses-cert: stamp GOLD 0437-FC0C-5723-C76A
TEST_F(DiagEndpointTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Post);
    api_test::expectNotServed(endpoint, HttpMethod::Put);
    EXPECT_EQ(source.runs.count, 0U);
}

/// Every failure of the source has its answer.
// uses-cert: stamp GOLD 881F-DFB2-722A-788F
TEST_F(DiagEndpointTest, ASourceFailureIsAnswered)
{
    for (const api::PortFailure failure : api_test::kAllFailures) {
        source.failure = failure;
        api_test::expectFailure(get(), api::PortDomain::Diagnostics, failure);
    }
}

/// A time-out of the diagnostics is a server error, not a conflict.
// uses-cert: stamp GOLD BA78-6B18-3E63-F4C0
TEST_F(DiagEndpointTest, ATimeoutIsAnInternalError)
{
    source.failure = api::PortFailure::Timeout;

    EXPECT_EQ(get().status, boot::HttpStatus::InternalError);
}

/// The longest list is served; one more is refused, not cut.
// uses-cert: stamp GOLD 9C48-873E-A10E-3F14
TEST_F(DiagEndpointTest, TooManyChecksAreRefused)
{
    source.current.checks.resize(api::kMaxDiagChecks);
    EXPECT_EQ(get().status, boot::HttpStatus::Ok);

    source.current.checks.emplace_back();
    expectRejected();
}

/// The task stacks are bounded the same way.
// uses-cert: stamp GOLD 782A-A288-49B7-ABD0
TEST_F(DiagEndpointTest, TooManyTasksAreRefused)
{
    source.current.system = api_test::sampleSystem();
    source.current.system->stacks.resize(api::kMaxDiagTasks);
    EXPECT_EQ(get().status, boot::HttpStatus::Ok);

    source.current.system->stacks.emplace_back();
    expectRejected();
}

}  // namespace
