// uses-cert: stamp-file GOLD 7A45-FB9B-6A31-A659
/// @file
/// GET and POST /api/tuner/af and GET /api/tuner/signal.

#include <gtest/gtest.h>

#include <string>

#include "api/follow_codec.hpp"
#include "api/follow_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_follow_ports.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using commands::CommandId;

constexpr char kOn[] = R"({"enabled":true})";

/// The fakes and the two endpoints over them.
// uses-cert: stamp GOLD 2969-24FC-4410-0CA1
struct Rig {
    api_test::FakeAfFollow follow;
    api_test::FakeSignalMeter meter;
    api_test::FakeCommandGate gate;
    api::AfFollowEndpoint af{follow, gate};
    api::SignalEndpoint signal{meter, gate};
};

// uses-cert: stamp GOLD FDF1-D946-8913-AA4F
boot::HttpResponse get(boot::IEndpoint& endpoint)
{
    return endpoint.handle(requestOf(HttpMethod::Get));
}

// uses-cert: stamp GOLD C447-FBEC-6282-A4CD
boot::HttpResponse post(boot::IEndpoint& endpoint, const std::string& body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

}  // namespace

// uses-cert: stamp GOLD 332E-82EA-28E3-DE40
TEST(FollowEndpoint, AGetReadsTheCountersAndChangesNothing)
{
    Rig rig;

    const auto response = get(rig.af);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeAfStats(rig.follow.view));
    EXPECT_EQ(rig.gate.asked, CommandId::RadioRead);
    EXPECT_TRUE(rig.follow.calls.changes.empty());
}

// uses-cert: stamp GOLD 9229-E6CF-DBD5-CD3C
TEST(FollowEndpoint, APostAppliesAndAnswersTheCounters)
{
    Rig rig;

    const auto response = post(rig.af, kOn);

    EXPECT_EQ(response.body, api::serializeAfStats(rig.follow.view));
    EXPECT_EQ(rig.gate.asked, CommandId::RadioControl);
    ASSERT_EQ(rig.follow.calls.changes.size(), 1U);
    EXPECT_EQ(rig.follow.calls.changes.front().follow,
              api::AfFollow::Enabled);
    EXPECT_EQ(rig.follow.calls.reads, 1U);
}

// uses-cert: stamp GOLD 4EC9-2879-5114-423B
TEST(FollowEndpoint, ABadBodyReachesNoPort)
{
    Rig rig;

    EXPECT_EQ(post(rig.af, "{}").body,
              R"({"status":"error","reason":"missing_field"})");
    EXPECT_EQ(post(rig.af, "on").body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.follow.calls.changes.empty());
}

// uses-cert: stamp GOLD 5004-DCF6-DA7C-6478
TEST(FollowEndpoint, TheFailuresOfTheFollowingAnswerAsTheTuner)
{
    Rig rig;
    for (const api::PortFailure failure : api_test::kAllFailures) {
        rig.follow.failure = failure;

        api_test::expectFailure(get(rig.af), api::PortDomain::Tuner,
                                failure);
        api_test::expectFailure(post(rig.af, kOn), api::PortDomain::Tuner,
                                failure);
    }
}

// uses-cert: stamp GOLD A4E8-72A4-5BCE-E5A1
TEST(FollowEndpoint, TheSignalIsReadFromTheMeter)
{
    Rig rig;

    const auto response = get(rig.signal);

    EXPECT_EQ(response.body, api::serializeSignalQuality(rig.meter.view));
    EXPECT_EQ(rig.gate.asked, CommandId::RadioRead);
    EXPECT_EQ(rig.meter.reads, 1U);
}

// uses-cert: stamp GOLD 9365-8107-741D-EB17
TEST(FollowEndpoint, AFailureOfTheMeterAnswersAsTheTuner)
{
    Rig rig;
    rig.meter.failure = api::PortFailure::AnalogOff;

    api_test::expectFailure(get(rig.signal), api::PortDomain::Tuner,
                            api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD CA79-877D-64B3-6A40
TEST(FollowEndpoint, ARefusedCommandOrMethodNeverReachesAPort)
{
    Rig rig;
    api_test::expectNotServed(rig.signal, HttpMethod::Post);
    api_test::expectNotServed(rig.af, HttpMethod::Put);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(get(rig.af));
    api_test::expectForbidden(post(rig.af, kOn));
    api_test::expectForbidden(get(rig.signal));
    EXPECT_EQ(rig.follow.calls.reads + rig.meter.reads, 0U);
    EXPECT_TRUE(rig.follow.calls.changes.empty());
}
