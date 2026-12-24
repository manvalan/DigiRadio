// uses-cert: stamp-file GOLD 0D30-4D2F-F9EB-6D06
/// @file
/// Host tests of the endpoint of the self boot EEPROM.

#include <gtest/gtest.h>

#include "api/dsp_eeprom_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_u14_control.hpp"
#include "platform_core/command_key_for_tests.hpp"
#include "u14_test_values.hpp"

namespace {

using api::PortDomain;
using boot::HttpMethod;

/// The endpoint over its fakes.
// uses-cert: stamp GOLD 07EC-103D-B0C6-AB4C
struct Rig {
    api_test::FakeU14Control eeprom;
    api_test::FakeCommandGate gate;
    commands::CommandDispatcher dispatcher;
    api::DspEepromEndpoint endpoint{eeprom, gate, dispatcher};

    // uses-cert: stamp GOLD 4747-61D2-9407-5E47
    boot::HttpResponse send(HttpMethod method)
    {
        return endpoint.handle(api_test::requestOf(method));
    }
};

}  // namespace

/// Before any read everything but state, phase and progress is null.
// uses-cert: stamp GOLD 4D97-C343-3F74-B870
TEST(DspEepromEndpoint, AnswersAnEmptyReport)
{
    Rig rig;
    const auto response = rig.send(HttpMethod::Get);
    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body,
        R"({"state":"not_verified","phase":"idle","reason":null,)"
        R"("signature":null,"observed_crc32":null,"done_percent":0,)"
        R"("checked_ms":null})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioRead);
    EXPECT_FALSE(rig.eeprom.asked);
}

/// A finished read shows what it found.
// uses-cert: stamp GOLD C2E5-E76F-218D-EF24
TEST(DspEepromEndpoint, AnswersAFullReport)
{
    Rig rig;
    rig.eeprom.view = {api::U14Verdict::Different, api::U14Work::Idle,
        api::U14Reason::Bus, api_test::kSignatureRead,
        core::Crc32{api_test::kCrcRead},
        core::Ratio<core::percent>{api_test::kPercentRead},
        core::Instant<core::ms>{
            core::Delay<core::ms>{api_test::kCheckedAtMs}}};
    EXPECT_EQ(rig.send(HttpMethod::Get).body,
        R"({"state":"different","phase":"idle","reason":"bus",)"
        R"("signature":41,"observed_crc32":4000000000,)"
        R"("done_percent":100,"checked_ms":5000})");
}

/// A POST asks for one read with a token of the HTTP channel.
// uses-cert: stamp GOLD CACF-05FF-DD0C-F0A1
TEST(DspEepromEndpoint, APostAsksForARead)
{
    Rig rig;
    const auto response = rig.send(HttpMethod::Post);
    EXPECT_EQ(response.body, R"({"status":"started"})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::DspEepromRead);
    EXPECT_EQ(rig.eeprom.asked, platform::CommandSource::Http);
}

/// A refused command reaches no port; a refused read says why.
// uses-cert: stamp GOLD ACCA-3B92-1CE3-0305
TEST(DspEepromEndpoint, RefusalsAreReported)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;
    api_test::expectForbidden(rig.send(HttpMethod::Post));
    api_test::expectForbidden(rig.send(HttpMethod::Get));
    EXPECT_FALSE(rig.eeprom.asked);
    rig.gate.answer = commands::Verdict::Allowed;
    for (const auto failure : api_test::kAllFailures) {
        rig.eeprom.failure = failure;
        api_test::expectFailure(
            rig.send(HttpMethod::Post), PortDomain::Audio, failure);
        api_test::expectFailure(
            rig.send(HttpMethod::Get), PortDomain::Audio, failure);
    }
}

/// A stored preference or an alarm is nobody asking now: no read starts.
// uses-cert: stamp GOLD BAC4-F6C2-17BE-8F9A
TEST(DspEepromEndpoint, OnlyAPersonStartsARead)
{
    Rig rig;
    for (const auto source : {platform::CommandSource::UserPreset,
             platform::CommandSource::Alarm}) {
        api_test::expectForbidden(
            rig.endpoint.start(platform::CommandAuthority::fromCommand(
                platform_test::CommandKeyForTests::make(), source)));
    }
    EXPECT_FALSE(rig.eeprom.asked);
}
