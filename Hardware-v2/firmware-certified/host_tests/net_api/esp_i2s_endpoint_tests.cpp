// uses-cert: stamp-file GOLD 8DA7-C12F-11B5-219E
/// @file
/// GET /api/board/esp-i2s and the POST of on and off.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/esp_i2s_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_esp_i2s_setting.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kConsent[] = R"({"confirm":"esp-i2s-on"})";

/// Bodies of on that do not carry the word.
constexpr auto kNoWord = std::to_array<const char*>(
    {"", "{}", R"({"confirm":"on"})", R"({"confirm":1})",
     R"({"confirm":"ESP-I2S-ON"})"});

/// The three endpoints over one fake.
// uses-cert: stamp GOLD A267-FD74-A57E-8EA8
struct Rig {
    api_test::FakeEspI2sSetting option;
    api_test::FakeCommandGate gate;
    commands::CommandDispatcher dispatcher;
    api::EspI2sPorts ports{dispatcher, option, gate};
    api::EspI2sQueryEndpoint query{option, gate};
    api::EspI2sSwitchEndpoint on{ports, dsp::Esp32I2s::On};
    api::EspI2sSwitchEndpoint off{ports, dsp::Esp32I2s::Off};

    // uses-cert: stamp GOLD BD66-EDED-44DB-CDBA
    boot::HttpResponse get()
    {
        return query.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD B916-AF52-2CFD-869A
    boot::HttpResponse turnOn(const char* body)
    {
        return on.handle(requestOf(HttpMethod::Post, body));
    }

    // uses-cert: stamp GOLD F458-85C2-927F-44A1
    boot::HttpResponse turnOff()
    {
        return off.handle(requestOf(HttpMethod::Post));
    }
};

}  // namespace

// uses-cert: stamp GOLD 9C08-1F43-681D-0033
TEST(EspI2sApi, TheQueryTellsAppliedAndStoredAndWritesNothing)
{
    Rig rig;
    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"applied":"off","origin":"absent","stored":"absent",)"
              R"("restart":"not_needed"})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::Status);
    EXPECT_TRUE(rig.option.stored.empty());
}

// uses-cert: stamp GOLD 5E11-0D55-86DE-0A97
TEST(EspI2sApi, AStoredValueThatDiffersNeedsARestart)
{
    Rig rig;
    rig.option.view.stored = std::optional(dsp::Esp32I2s::On);

    EXPECT_EQ(rig.get().body,
              R"({"applied":"off","origin":"absent","stored":"on",)"
              R"("restart":"needed"})");
}

// uses-cert: stamp GOLD 25EA-A3C0-5CA9-3F54
TEST(EspI2sApi, AStoreThatCannotBeReadIsUnreadable)
{
    Rig rig;
    rig.option.view = {{dsp::Esp32I2s::Off, dsp::OptionOrigin::ReadError},
                       std::unexpected(dsp::DspError::BadArgument)};

    EXPECT_EQ(rig.get().body,
              R"({"applied":"off","origin":"read_error",)"
              R"("stored":"unreadable","restart":"not_needed"})");
}

// uses-cert: stamp GOLD 7128-CDD0-98E8-2212
TEST(EspI2sApi, OnNeedsTheWordAndAppliesAtTheNextRestart)
{
    Rig rig;
    const auto response = rig.turnOn(kConsent);

    EXPECT_EQ(response.body, R"({"status":"stored","restart":"needed"})");
    ASSERT_EQ(rig.option.stored.size(), 1U);
    EXPECT_EQ(rig.option.stored.front(), dsp::Esp32I2s::On);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::BoardOptionWrite);
}

// uses-cert: stamp GOLD 3AC4-CCE6-7B54-E996
TEST(EspI2sApi, OnWithoutTheWordStoresNothing)
{
    Rig rig;
    for (const char* body : kNoWord) {
        const auto response = rig.turnOn(body);
        EXPECT_EQ(response.status, HttpStatus::Conflict) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"not_confirmed"})") << body;
    }
    EXPECT_EQ(rig.turnOn("x").body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.option.stored.empty());
}

// uses-cert: stamp GOLD 169E-2AB4-FF0D-6515
TEST(EspI2sApi, OffNeedsNoWordAndIsStoredEvenWhenAbsent)
{
    Rig rig;
    const auto response = rig.turnOff();

    EXPECT_EQ(response.body,
              R"({"status":"stored","restart":"not_needed"})");
    ASSERT_EQ(rig.option.stored.size(), 1U);
    EXPECT_EQ(rig.option.stored.front(), dsp::Esp32I2s::Off);
}

// uses-cert: stamp GOLD 0C86-4E24-3544-A0D9
TEST(EspI2sApi, AFailedStoreOrQueryKeepsItsRow)
{
    Rig rig;
    rig.option.storeFailure = api::PortFailure::StoreFailed;
    api_test::expectFailure(rig.turnOff(), api::PortDomain::System,
                            api::PortFailure::StoreFailed);
    rig.option.readFailure = api::PortFailure::Unavailable;
    api_test::expectFailure(rig.turnOn(kConsent), api::PortDomain::System,
                            api::PortFailure::Unavailable);
    api_test::expectFailure(rig.get(), api::PortDomain::System,
                            api::PortFailure::Unavailable);
    EXPECT_EQ(rig.option.stored.size(), 1U);
}

// uses-cert: stamp GOLD 42F8-1C83-1DE5-EA15
TEST(EspI2sApi, ARefusedCommandAndAWrongMethodReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.query, HttpMethod::Post);
    api_test::expectNotServed(rig.on, HttpMethod::Get);
    api_test::expectNotServed(rig.off, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.turnOn(kConsent));
    api_test::expectForbidden(rig.turnOff());
    EXPECT_TRUE(rig.option.stored.empty());
}
