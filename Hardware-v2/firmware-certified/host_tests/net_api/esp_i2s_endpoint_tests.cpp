// uses-cert: stamp-file GOLD 0C0F-7807-BC96-1E8D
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
// uses-cert: stamp GOLD 9FAB-4DB0-6FB9-4B65
struct Rig {
    api_test::FakeEspI2sSetting option;
    api_test::FakeCommandGate gate;
    commands::CommandDispatcher dispatcher;
    api::EspI2sPorts ports{dispatcher, option, gate};
    api::EspI2sQueryEndpoint query{option, gate};
    api::EspI2sSwitchEndpoint on{ports, dsp::Esp32I2s::On};
    api::EspI2sSwitchEndpoint off{ports, dsp::Esp32I2s::Off};

    // uses-cert: stamp GOLD 6133-FEAC-FA6B-CB41
    boot::HttpResponse get()
    {
        return query.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD 471C-1B43-7748-0059
    boot::HttpResponse turnOn(const char* body)
    {
        return on.handle(requestOf(HttpMethod::Post, body));
    }

    // uses-cert: stamp GOLD 0F22-5561-2361-5A3C
    boot::HttpResponse turnOff()
    {
        return off.handle(requestOf(HttpMethod::Post));
    }
};

}  // namespace

// uses-cert: stamp GOLD E882-6C76-2CDD-7057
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

// uses-cert: stamp GOLD 4BDD-2108-FF8E-E473
TEST(EspI2sApi, AStoredValueThatDiffersNeedsARestart)
{
    Rig rig;
    rig.option.view.stored = std::optional(dsp::Esp32I2s::On);

    EXPECT_EQ(rig.get().body,
              R"({"applied":"off","origin":"absent","stored":"on",)"
              R"("restart":"needed"})");
}

// uses-cert: stamp GOLD 573D-C646-9228-69DA
TEST(EspI2sApi, AStoreThatCannotBeReadIsUnreadable)
{
    Rig rig;
    rig.option.view = {{dsp::Esp32I2s::Off, dsp::OptionOrigin::ReadError},
                       std::unexpected(dsp::DspError::BadArgument)};

    EXPECT_EQ(rig.get().body,
              R"({"applied":"off","origin":"read_error",)"
              R"("stored":"unreadable","restart":"not_needed"})");
}

// uses-cert: stamp GOLD 89C4-540D-2E3B-A13A
TEST(EspI2sApi, OnNeedsTheWordAndAppliesAtTheNextRestart)
{
    Rig rig;
    const auto response = rig.turnOn(kConsent);

    EXPECT_EQ(response.body, R"({"status":"stored","restart":"needed"})");
    ASSERT_EQ(rig.option.stored.size(), 1U);
    EXPECT_EQ(rig.option.stored.front(), dsp::Esp32I2s::On);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::BoardOptionWrite);
}

// uses-cert: stamp GOLD 3054-B272-1CC3-6B99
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

// uses-cert: stamp GOLD A456-CE4B-03CF-79D1
TEST(EspI2sApi, OffNeedsNoWordAndIsStoredEvenWhenAbsent)
{
    Rig rig;
    const auto response = rig.turnOff();

    EXPECT_EQ(response.body,
              R"({"status":"stored","restart":"not_needed"})");
    ASSERT_EQ(rig.option.stored.size(), 1U);
    EXPECT_EQ(rig.option.stored.front(), dsp::Esp32I2s::Off);
}

// uses-cert: stamp GOLD FDAF-3B19-4840-69BA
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

// uses-cert: stamp GOLD 7D7C-1BE8-524F-0688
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
