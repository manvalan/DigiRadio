// uses-cert: stamp-file GOLD B59B-C5AD-9D6B-1BB3
/// @file
/// The five sound preset routes.
#include <gtest/gtest.h>

#include <span>
#include <string>

#include "api/preset_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_sound_presets.hpp"
#include "preset_test_constants.hpp"
#include "preset_test_samples.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kMissing[] = R"({"status":"error","reason":"missing_field"})";

/// The five endpoints over one fake bank.
// uses-cert: stamp GOLD 300F-FAAD-F496-AF87
struct Rig {
    api_test::FakeSoundPresets presets;
    api_test::FakeCommandGate gate;
    api::PresetListEndpoint list{presets, gate};
    api::PresetApplyEndpoint apply{presets, gate};
    api::PresetSaveEndpoint save{presets, gate};
    api::PresetEraseEndpoint erase{presets, gate};
    api::PresetDefaultsEndpoint defaults{presets, gate};
};

// uses-cert: stamp GOLD D7E7-CCD2-3FDA-60E5
boot::HttpResponse post(boot::IEndpoint& endpoint, const char* body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

/// Each body asks for its write and is answered with the list.
// uses-cert: stamp GOLD 0E01-5128-AFCE-E1E1
void expectWrites(Rig& rig, boot::IEndpoint& endpoint,
                  std::span<const api_test::PresetWrite> cases)
{
    rig.presets.stored = api_test::sampleBank();
    for (const auto& wanted : cases) {
        EXPECT_EQ(post(endpoint, wanted.body).body, api_test::kBankJson);
        ASSERT_FALSE(rig.presets.writes.empty()) << wanted.body;
        EXPECT_EQ(rig.presets.writes.back(), wanted.line);
    }
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioWrite);
}

/// Each body is refused as the legacy refused it.
// uses-cert: stamp GOLD 7113-F9C8-AE1F-D5F1
void expectRefused(Rig& rig, boot::IEndpoint& endpoint,
                   std::span<const char* const> bodies)
{
    for (const char* body : bodies) {
        const auto response = post(endpoint, body);
        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body, kMissing) << body;
    }
    EXPECT_TRUE(rig.presets.writes.empty());
}

}  // namespace

// uses-cert: stamp GOLD 0B6A-173C-39C4-DFB2
TEST(PresetApi, TheBankIsListedAsTheLegacyDid)
{
    Rig rig;
    rig.presets.stored = api_test::sampleBank();

    const auto response = rig.list.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api_test::kBankJson);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::AudioRead);
    EXPECT_TRUE(rig.presets.writes.empty());
}

// uses-cert: stamp GOLD 3650-998D-AFAB-5B20
TEST(PresetApi, ARecallTakesFactoryAndUserIds)
{
    Rig rig;
    expectWrites(rig, rig.apply, api_test::kApplies);
}

// uses-cert: stamp GOLD B63D-1979-2C2E-2946
TEST(PresetApi, ASaveTakesASlotAndAShortName)
{
    Rig rig;
    expectWrites(rig, rig.save, api_test::kSaves);
}

// uses-cert: stamp GOLD 8D5A-20EB-51D1-91D4
TEST(PresetApi, AnEraseTakesASlot)
{
    Rig rig;
    expectWrites(rig, rig.erase, api_test::kErases);
}

// uses-cert: stamp GOLD 2A64-93B5-9641-F7AD
TEST(PresetApi, TheDefaultsTakeAnIdOrNull)
{
    Rig rig;
    expectWrites(rig, rig.defaults, api_test::kDefaults);
}

// uses-cert: stamp GOLD 3BA4-5586-9CC9-22B4
TEST(PresetApi, ABadRecallAsksNothing)
{
    Rig rig;
    expectRefused(rig, rig.apply, api_test::kBadIds);
}

// uses-cert: stamp GOLD 69B0-5CD2-3677-18D3
TEST(PresetApi, ABadSaveAsksNothing)
{
    Rig rig;
    expectRefused(rig, rig.save, api_test::kBadSaves);
}

// uses-cert: stamp GOLD 1042-45B7-169C-43CA
TEST(PresetApi, ABadEraseAsksNothing)
{
    Rig rig;
    expectRefused(rig, rig.erase, api_test::kBadSlots);
}

// uses-cert: stamp GOLD F857-C0CF-05ED-709F
TEST(PresetApi, BadDefaultsAskNothing)
{
    Rig rig;
    expectRefused(rig, rig.defaults, api_test::kBadDefaults);
}

// uses-cert: stamp GOLD 49AB-845B-7BB1-FDCE
TEST(PresetApi, AnEmptySlotIsNamedSo)
{
    Rig rig;
    rig.presets.failure = api::PortFailure::NotFound;

    const auto response = post(rig.apply, api_test::kApplies[0].body);

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"empty_slot"})");
}

// uses-cert: stamp GOLD A164-F978-D115-B5BD
TEST(PresetApi, AFailureOfTheStoreOrTheAnalogKeepsItsRow)
{
    Rig rig;
    rig.presets.failure = api::PortFailure::StoreFailed;
    api_test::expectFailure(post(rig.save, api_test::kSaves[0].body),
                            api::PortDomain::Audio,
                            api::PortFailure::StoreFailed);
    rig.presets.failure = api::PortFailure::AnalogOff;
    api_test::expectFailure(rig.list.handle(requestOf(HttpMethod::Get)),
                            api::PortDomain::Audio,
                            api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD 4865-5A42-D51E-B5E2
TEST(PresetApi, OtherMethodsReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.list, HttpMethod::Post);
    api_test::expectNotServed(rig.apply, HttpMethod::Get);
    api_test::expectNotServed(rig.save, HttpMethod::Put);
    api_test::expectNotServed(rig.erase, HttpMethod::Get);
    api_test::expectNotServed(rig.defaults, HttpMethod::Get);
    EXPECT_TRUE(rig.presets.writes.empty());
}

// uses-cert: stamp GOLD 37D8-F973-6BEF-21A0
TEST(PresetApi, ARefusedCommandReachesNoPort)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.list.handle(requestOf(HttpMethod::Get)));
    api_test::expectForbidden(post(rig.apply, api_test::kApplies[0].body));
    api_test::expectForbidden(post(rig.save, api_test::kSaves[0].body));
    api_test::expectForbidden(post(rig.erase, api_test::kErases[0].body));
    api_test::expectForbidden(
        post(rig.defaults, api_test::kDefaults[0].body));
    EXPECT_TRUE(rig.presets.writes.empty());
}
