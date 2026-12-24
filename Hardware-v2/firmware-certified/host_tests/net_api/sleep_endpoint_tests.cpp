// uses-cert: stamp-file GOLD 754D-6AB1-1BE2-339A
/// @file
/// GET and POST /api/system/sleep.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/sleep_endpoint.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_sleep_control.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kIdle[] =
    R"({"active":false,"seconds_left":0,"minutes":0})";

/// Bodies the legacy firmware answers invalid_minutes to.
constexpr auto kBadBodies = std::to_array<const char*>(
    {"x", "{}", R"({"minutes":-1})", R"({"minutes":721})",
     R"({"minutes":1.5})", R"({"minutes":"30"})"});

/// The endpoint over its fakes.
// uses-cert: stamp GOLD A37E-7FDF-A2C6-B58A
struct Rig {
    api_test::FakeSleepMailbox sleep;
    api_test::FakeCommandGate gate;
    api::SleepTimerEndpoint endpoint{sleep, gate};

    // uses-cert: stamp GOLD FDDC-75A8-7B0E-EE9C
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD A2F8-8ECD-FE10-6FC0
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

/// The request that starts a sleep of those minutes.
// uses-cert: stamp GOLD 25FA-F67D-43BB-53FE
svc::SleepRequest startOf(int minutes)
{
    return svc::SleepStart{
        *svc::SleepMinutes::make(core::Delay<svc::minute>{minutes})};
}

}  // namespace

// uses-cert: stamp GOLD D477-AE4B-2AAC-5A56
TEST(SleepTimerApi, AGetOfAnIdleTimerAsksNothing)
{
    Rig rig;

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kIdle);
    EXPECT_TRUE(rig.sleep.asked.empty());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerRead);
}

// uses-cert: stamp GOLD A495-201E-B4DE-BB92
TEST(SleepTimerApi, AGetOfARunningTimerAnswersTheTimeLeft)
{
    Rig rig;
    rig.sleep.said = {svc::SleepPhase::Fading, api_test::kSecondsLeft, 0,
                      core::Delay<svc::minute>{api_test::kSleepMinutes}};

    EXPECT_EQ(rig.get().body,
              R"({"active":true,"seconds_left":25,"minutes":30})");
}

// uses-cert: stamp GOLD DDCB-E5C0-A0D6-F1BE
TEST(SleepTimerApi, AStartAnswersItsWholeLength)
{
    Rig rig;

    const auto response = rig.post(R"({"minutes":30})");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, 
              R"({"active":true,"seconds_left":1800,"minutes":30})");
    ASSERT_EQ(rig.sleep.asked.size(), 1U);
    EXPECT_EQ(rig.sleep.asked.front(), startOf(api_test::kSleepMinutes));
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerWrite);
}

// uses-cert: stamp GOLD 718E-8443-2543-5920
TEST(SleepTimerApi, TheLimitsOfTheContractAreAccepted)
{
    Rig rig;

    EXPECT_EQ(rig.post(R"({"minutes":1})").status, HttpStatus::Ok);
    EXPECT_EQ(rig.post(R"({"minutes":720})").status, HttpStatus::Ok);
    EXPECT_EQ(rig.sleep.asked.back(), startOf(api_test::kLongestSleepMinutes));
}

// uses-cert: stamp GOLD 5CAC-325F-7DEC-D6B0
TEST(SleepTimerApi, ZeroCancels)
{
    Rig rig;

    EXPECT_EQ(rig.post(R"({"minutes":0})").body, kIdle);
    EXPECT_EQ(rig.sleep.asked.front(), svc::SleepRequest{svc::SleepCancel{}});
}

// uses-cert: stamp GOLD 07CF-C3AF-20C3-B51F
TEST(SleepTimerApi, AnEmptyBodyIsTheLegacyError)
{
    Rig rig;

    const auto response = rig.post("");

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(response.body, R"({"error":"empty_body"})");
    EXPECT_TRUE(rig.sleep.asked.empty());
}

// uses-cert: stamp GOLD 3D20-00EC-D0D5-CAF8
TEST(SleepTimerApi, AnyOtherBodyIsInvalidMinutes)
{
    Rig rig;

    for (const char* body : kBadBodies) {
        const auto response = rig.post(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body, R"({"error":"invalid_minutes"})") << body;
    }
    EXPECT_TRUE(rig.sleep.asked.empty());
}

// uses-cert: stamp GOLD 8388-BA20-FD04-098B
TEST(SleepTimerApi, AStartWithTheAnalogSectionOffIsRefused)
{
    Rig rig;
    rig.sleep.refusal = svc::SleepRequestError::AnalogOff;

    api_test::expectFailure(rig.post(R"({"minutes":30})"),
                            api::PortDomain::System,
                            api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD 1D50-E228-A194-CF14
TEST(SleepTimerApi, ARefusedCommandAndAPutReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Put);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.post(R"({"minutes":30})"));

    EXPECT_TRUE(rig.sleep.asked.empty());
}
