// uses-cert: stamp-file GOLD 52B1-A18E-9835-B75C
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
// uses-cert: stamp GOLD AD62-714D-7464-B8A3
struct Rig {
    api_test::FakeSleepMailbox sleep;
    api_test::FakeCommandGate gate;
    api::SleepTimerEndpoint endpoint{sleep, gate};

    // uses-cert: stamp GOLD D614-7120-CA21-9B7E
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD EBCE-6296-C90A-1444
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

/// The request that starts a sleep of those minutes.
// uses-cert: stamp GOLD F717-73FB-4534-D2C2
svc::SleepRequest startOf(int minutes)
{
    return svc::SleepStart{
        *svc::SleepMinutes::make(core::Delay<svc::minute>{minutes})};
}

}  // namespace

// uses-cert: stamp GOLD 4F51-8439-9D74-D1BD
TEST(SleepTimerApi, AGetOfAnIdleTimerAsksNothing)
{
    Rig rig;

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kIdle);
    EXPECT_TRUE(rig.sleep.asked.empty());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerRead);
}

// uses-cert: stamp GOLD 0651-53D4-8F15-96C9
TEST(SleepTimerApi, AGetOfARunningTimerAnswersTheTimeLeft)
{
    Rig rig;
    rig.sleep.said = {svc::SleepPhase::Fading, api_test::kSecondsLeft, 0,
                      core::Delay<svc::minute>{api_test::kSleepMinutes}};

    EXPECT_EQ(rig.get().body,
              R"({"active":true,"seconds_left":25,"minutes":30})");
}

// uses-cert: stamp GOLD 56F3-B21C-2AA5-8792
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

// uses-cert: stamp GOLD 44CC-B175-3349-A154
TEST(SleepTimerApi, TheLimitsOfTheContractAreAccepted)
{
    Rig rig;

    EXPECT_EQ(rig.post(R"({"minutes":1})").status, HttpStatus::Ok);
    EXPECT_EQ(rig.post(R"({"minutes":720})").status, HttpStatus::Ok);
    EXPECT_EQ(rig.sleep.asked.back(), startOf(api_test::kLongestSleepMinutes));
}

// uses-cert: stamp GOLD F0D6-76CF-69F2-83DC
TEST(SleepTimerApi, ZeroCancels)
{
    Rig rig;

    EXPECT_EQ(rig.post(R"({"minutes":0})").body, kIdle);
    EXPECT_EQ(rig.sleep.asked.front(), svc::SleepRequest{svc::SleepCancel{}});
}

// uses-cert: stamp GOLD C592-82A0-759F-0313
TEST(SleepTimerApi, AnEmptyBodyIsTheLegacyError)
{
    Rig rig;

    const auto response = rig.post("");

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(response.body, R"({"error":"empty_body"})");
    EXPECT_TRUE(rig.sleep.asked.empty());
}

// uses-cert: stamp GOLD 2000-4D48-B6A8-109A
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

// uses-cert: stamp GOLD 1E3E-9F33-AF3C-0F28
TEST(SleepTimerApi, AStartWithTheAnalogSectionOffIsRefused)
{
    Rig rig;
    rig.sleep.refusal = svc::SleepRequestError::AnalogOff;

    api_test::expectFailure(rig.post(R"({"minutes":30})"),
                            api::PortDomain::System,
                            api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD 1103-6E21-AF45-1C2E
TEST(SleepTimerApi, ARefusedCommandAndAPutReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Put);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.post(R"({"minutes":30})"));

    EXPECT_TRUE(rig.sleep.asked.empty());
}
