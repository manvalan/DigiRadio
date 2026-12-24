// uses-cert: stamp-file GOLD EBED-8D07-F74A-00EF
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
// uses-cert: stamp GOLD 4593-9868-BB46-7BE2
class FakeRecovery final : public boot::IEndpoint {
public:
    /// Answer of every call.
    boot::HttpResponse answer = boot::restartingResponse();
    /// Method of every call received.
    std::vector<HttpMethod> calls;

    /// The chosen answer.
    // uses-cert: stamp GOLD 9D7C-4C6A-4224-385E
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override
    {
        calls.push_back(request.method);
        return answer;
    }
};

/// The alias over the fake recovery.
// uses-cert: stamp GOLD 1ECF-F136-F074-FF1D
struct Rig {
    FakeRecovery recovery;
    api_test::FakeCommandGate gate;
    api::LegacyRecoveryAnswer safe{recovery, gate};
};

}  // namespace

// uses-cert: stamp GOLD 5448-9C41-323B-3D56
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

// uses-cert: stamp GOLD 8B32-178D-4503-94AD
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

// uses-cert: stamp GOLD 9FC6-D374-1971-C105
TEST(LegacyRecoveryAnswer, AnotherFailureKeepsItsAnswer)
{
    Rig rig;
    rig.recovery.answer =
        boot::failureResponse(EndpointFailure::SlotTableFailed);

    const auto response = rig.safe.handle(requestOf(HttpMethod::Post));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, rig.recovery.answer.body);
}

// uses-cert: stamp GOLD D327-2D15-989F-9264
TEST(LegacyRecoveryAnswer, ARefusedCommandAndAGetNeverRestart)
{
    Rig rig;
    api_test::expectNotServed(rig.safe, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.safe.handle(requestOf(HttpMethod::Post)));

    EXPECT_EQ(rig.recovery.calls.size(), 0U);
}
