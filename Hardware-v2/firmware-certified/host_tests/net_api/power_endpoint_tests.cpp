// uses-cert: stamp-file GOLD 79AC-BEC1-ED1A-38D1
/// @file
/// GET and POST /api/system/power.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/power_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_standby_control.hpp"

namespace {

using api::PowerState;
using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kOn[] = R"({"state":"on"})";
constexpr char kStandby[] = R"({"state":"standby"})";

/// A refused body and its reason.
// uses-cert: stamp GOLD 1319-F3D0-BF72-2EDF
struct BadBody {
    const char* body;
    const char* reason;
};

constexpr auto kBadBodies = std::to_array<BadBody>({
    {"", "invalid_json"},
    {"on", "invalid_json"},
    {"{}", "missing_field"},
    {R"({"state":1})", "missing_field"},
    {R"({"state":"off"})", "invalid_json"},
});

/// The endpoint over its fakes.
// uses-cert: stamp GOLD 3DE3-30B9-F26C-62DB
struct Rig {
    api_test::FakeStandbyControl standby;
    api_test::FakeCommandGate gate;
    api::PowerEndpoint endpoint{standby, gate};

    // uses-cert: stamp GOLD F81C-9FCA-AA0D-E1BB
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD FDCD-6352-ABB0-AE0B
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

// uses-cert: stamp GOLD 6C50-C0DD-846F-D818
std::string errorBody(const char* reason)
{
    return std::string(R"({"status":"error","reason":")") + reason + R"("})";
}

}  // namespace

// uses-cert: stamp GOLD BE45-9E18-048D-D1A2
TEST(Power, AGetAnswersTheStateAndChangesNothing)
{
    Rig rig;
    rig.standby.current = PowerState::Standby;

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kStandby);
    EXPECT_TRUE(rig.standby.asked.empty());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::SystemRead);
}

// uses-cert: stamp GOLD 035C-19C2-5B62-02F4
TEST(Power, APostChangesTheStateAndAnswersIt)
{
    Rig rig;

    EXPECT_EQ(rig.post(kStandby).body, kStandby);
    EXPECT_EQ(rig.post(kOn).body, kOn);
    EXPECT_EQ(rig.standby.current, PowerState::On);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::PowerControl);
}

// uses-cert: stamp GOLD 3243-1172-CFF2-BA65
TEST(Power, ABadBodyNeverReachesThePort)
{
    Rig rig;

    for (const BadBody& bad : kBadBodies) {
        const auto response = rig.post(bad.body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << bad.body;
        EXPECT_EQ(response.body, errorBody(bad.reason)) << bad.body;
    }
    EXPECT_TRUE(rig.standby.asked.empty());
}

// uses-cert: stamp GOLD 43BC-033C-67E8-1760
TEST(Power, OnWithTheAnalogSectionOffIsRefused)
{
    Rig rig;
    rig.standby.current = PowerState::Standby;
    rig.standby.failure = api::PortFailure::AnalogOff;

    const auto response = rig.post(kOn);

    EXPECT_EQ(response.status, HttpStatus::ServiceUnavailable);
    EXPECT_EQ(response.body, errorBody("analog_off"));
    EXPECT_EQ(rig.standby.current, PowerState::Standby);
}

// uses-cert: stamp GOLD F4B4-AF97-6221-3ECA
TEST(Power, AChangeTheDeviceRefusesIsDspFailed)
{
    Rig rig;
    rig.standby.failure = api::PortFailure::Rejected;

    const auto response = rig.post(kStandby);

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, errorBody("dsp_failed"));
}

// uses-cert: stamp GOLD 6CCF-A5EE-A70A-7F31
TEST(Power, AStateThatCanNotBeReadIsReported)
{
    Rig rig;
    rig.standby.failure = api::PortFailure::Unavailable;

    api_test::expectFailure(rig.get(), api::PortDomain::System,
                            api::PortFailure::Unavailable);
}

// uses-cert: stamp GOLD AB11-E79F-23FD-EC30
TEST(Power, ARefusedCommandAndAPutReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Put);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.post(kOn));

    EXPECT_TRUE(rig.standby.asked.empty());
}
