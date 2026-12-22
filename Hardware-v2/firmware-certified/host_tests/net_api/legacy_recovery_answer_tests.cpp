// uses-cert: stamp-file GOLD B471-7B49-0C01-A13B
/// @file
/// POST /api/system/safe: the recovery answered in the legacy form.

#include <gtest/gtest.h>

#include <vector>

#include "api/legacy_recovery_answer.hpp"
#include "boot/endpoint_response.hpp"
#include "endpoint_test_support.hpp"

namespace {

using api_test::requestOf;
using boot::EndpointFailure;
using boot::HttpMethod;
using boot::HttpStatus;

/// A recovery that answers what the test chose and counts the calls.
// uses-cert: stamp GOLD BBCD-D9F0-A0D6-72DE
class FakeRecovery final : public boot::IEndpoint {
public:
    /// Answer of every call.
    boot::HttpResponse answer = boot::restartingResponse();
    /// Method of every call received.
    std::vector<HttpMethod> calls;

    /// The chosen answer.
    // uses-cert: stamp GOLD 6321-B98D-E6EA-CDC7
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override
    {
        calls.push_back(request.method);
        return answer;
    }
};

/// The alias over the fake recovery.
// uses-cert: stamp GOLD C2D3-019C-F225-40E4
struct Rig {
    FakeRecovery recovery;
    api_test::FakeCommandGate gate;
    api::LegacyRecoveryAnswer safe{recovery, gate};
};

}  // namespace

// uses-cert: stamp GOLD 4569-411C-01E4-5E44
TEST(LegacyRecoveryAnswer, ASuccessSaysTheSafeImageRestarts)
{
    Rig rig;

    const auto response = rig.safe.handle(requestOf(HttpMethod::Post));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"status":"restarting into the safe image"})");
    EXPECT_EQ(rig.recovery.calls.size(), 1U);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::SafeRestart);
}

// uses-cert: stamp GOLD 45C2-75B4-364D-953F
TEST(LegacyRecoveryAnswer, NoSafeImageIsTheLegacyConflict)
{
    Rig rig;
    rig.recovery.answer =
        boot::failureResponse(EndpointFailure::NoSafeImage);

    const auto response = rig.safe.handle(requestOf(HttpMethod::Post));

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              R"({"error":"no safe image in the other slot"})");
}

// uses-cert: stamp GOLD 39E5-8845-44FC-8044
TEST(LegacyRecoveryAnswer, AnotherFailureKeepsItsAnswer)
{
    Rig rig;
    rig.recovery.answer =
        boot::failureResponse(EndpointFailure::SlotTableFailed);

    const auto response = rig.safe.handle(requestOf(HttpMethod::Post));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, rig.recovery.answer.body);
}

// uses-cert: stamp GOLD 6E35-8AFA-F493-45A4
TEST(LegacyRecoveryAnswer, ARefusedCommandAndAGetNeverRestart)
{
    Rig rig;
    api_test::expectNotServed(rig.safe, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.safe.handle(requestOf(HttpMethod::Post)));

    EXPECT_EQ(rig.recovery.calls.size(), 0U);
}
