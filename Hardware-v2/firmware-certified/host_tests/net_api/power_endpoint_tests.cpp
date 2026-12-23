// uses-cert: stamp-file GOLD 1F9D-52AB-4633-043C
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
// uses-cert: stamp GOLD 4E41-E0F4-3E0E-C0F8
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
// uses-cert: stamp GOLD 93D1-950F-627D-44DB
struct Rig {
    api_test::FakeStandbyControl standby;
    api_test::FakeCommandGate gate;
    api::PowerEndpoint endpoint{standby, gate};

    // uses-cert: stamp GOLD D2C0-7E45-CD55-39EA
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD 3510-B2F0-9051-B412
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

// uses-cert: stamp GOLD 47E4-525A-3BA0-D2A1
std::string errorBody(const char* reason)
{
    return std::string(R"({"status":"error","reason":")") + reason + R"("})";
}

}  // namespace

// uses-cert: stamp GOLD FA4B-6947-D194-1133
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

// uses-cert: stamp GOLD 5746-11A3-3BDF-A62C
TEST(Power, APostChangesTheStateAndAnswersIt)
{
    Rig rig;

    EXPECT_EQ(rig.post(kStandby).body, kStandby);
    EXPECT_EQ(rig.post(kOn).body, kOn);
    EXPECT_EQ(rig.standby.current, PowerState::On);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::PowerControl);
}

// uses-cert: stamp GOLD AE22-2762-7915-9448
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

// uses-cert: stamp GOLD F2D1-746D-0870-62A7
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

// uses-cert: stamp GOLD F192-83F7-80D7-9884
TEST(Power, AChangeTheDeviceRefusesIsDspFailed)
{
    Rig rig;
    rig.standby.failure = api::PortFailure::Rejected;

    const auto response = rig.post(kStandby);

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, errorBody("dsp_failed"));
}

// uses-cert: stamp GOLD 3D4C-75E3-C38C-51D3
TEST(Power, AStateThatCanNotBeReadIsReported)
{
    Rig rig;
    rig.standby.failure = api::PortFailure::Unavailable;

    api_test::expectFailure(rig.get(), api::PortDomain::System,
                            api::PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 0ECE-1837-88F7-1D15
TEST(Power, ARefusedCommandAndAPutReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Put);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.post(kOn));

    EXPECT_TRUE(rig.standby.asked.empty());
}
