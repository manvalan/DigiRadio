// uses-cert: stamp-file GOLD 4BC0-26C5-3A94-1D78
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
// uses-cert: stamp GOLD 961E-513B-F4DE-97C5
class DiagEndpointTest : public ::testing::Test {
protected:
    api_test::FakeDiagSource source;
    api_test::FakeCommandGate gate;
    api::DiagEndpoint endpoint{source, gate};

    /// The answer to a GET.
    // uses-cert: stamp GOLD 36B1-FC4A-8495-2A5B
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    /// The answer when the port refuses the report.
    // uses-cert: stamp GOLD 1CBB-123A-9596-2CAB
    void expectRejected()
    {
        api_test::expectFailure(get(), api::PortDomain::Diagnostics,
                                api::PortFailure::Rejected);
    }
};

/// GET asks the Diag command and answers the report of one run.
// uses-cert: stamp GOLD 4B0E-A657-7A0E-5319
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
// uses-cert: stamp GOLD 51D1-891A-1587-911C
TEST_F(DiagEndpointTest, ARefusedCommandReadsNothing)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(get());
    EXPECT_EQ(source.runs.count, 0U);
}

/// POST and PUT are not served and read nothing.
// uses-cert: stamp GOLD D2F9-5453-1958-155B
TEST_F(DiagEndpointTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Post);
    api_test::expectNotServed(endpoint, HttpMethod::Put);
    EXPECT_EQ(source.runs.count, 0U);
}

/// Every failure of the source has its answer.
// uses-cert: stamp GOLD CBB0-DCB2-E025-ADBE
TEST_F(DiagEndpointTest, ASourceFailureIsAnswered)
{
    for (const api::PortFailure failure : api_test::kAllFailures) {
        source.failure = failure;
        api_test::expectFailure(get(), api::PortDomain::Diagnostics, failure);
    }
}

/// A time-out of the diagnostics is a server error, not a conflict.
// uses-cert: stamp GOLD F252-12E9-B5A7-A909
TEST_F(DiagEndpointTest, ATimeoutIsAnInternalError)
{
    source.failure = api::PortFailure::Timeout;

    EXPECT_EQ(get().status, boot::HttpStatus::InternalError);
}

/// The longest list is served; one more is refused, not cut.
// uses-cert: stamp GOLD 28A6-4238-ED4A-E250
TEST_F(DiagEndpointTest, TooManyChecksAreRefused)
{
    source.current.checks.resize(api::kMaxDiagChecks);
    EXPECT_EQ(get().status, boot::HttpStatus::Ok);

    source.current.checks.emplace_back();
    expectRejected();
}

/// The task stacks are bounded the same way.
// uses-cert: stamp GOLD 985A-80B6-7BDA-A931
TEST_F(DiagEndpointTest, TooManyTasksAreRefused)
{
    source.current.system = api_test::sampleSystem();
    source.current.system->stacks.resize(api::kMaxDiagTasks);
    EXPECT_EQ(get().status, boot::HttpStatus::Ok);

    source.current.system->stacks.emplace_back();
    expectRejected();
}

}  // namespace
