// uses-cert: stamp-file GOLD A2B3-D452-5204-F8F2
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
// uses-cert: stamp GOLD 72A9-12E7-E260-DFDF
struct Rig {
    api_test::FakeSoundPresets presets;
    api_test::FakeCommandGate gate;
    api::PresetListEndpoint list{presets, gate};
    api::PresetApplyEndpoint apply{presets, gate};
    api::PresetSaveEndpoint save{presets, gate};
    api::PresetEraseEndpoint erase{presets, gate};
    api::PresetDefaultsEndpoint defaults{presets, gate};
};

// uses-cert: stamp GOLD AE45-1E7E-8764-F2F8
boot::HttpResponse post(boot::IEndpoint& endpoint, const char* body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

/// Each body asks for its write and is answered with the list.
// uses-cert: stamp GOLD C172-535B-2D8C-E0B6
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
// uses-cert: stamp GOLD 184F-BAB5-BCDE-FEE5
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

// uses-cert: stamp GOLD 2E45-24BE-BDEE-C61B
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

// uses-cert: stamp GOLD 2528-12BC-02D5-F7C9
TEST(PresetApi, ARecallTakesFactoryAndUserIds)
{
    Rig rig;
    expectWrites(rig, rig.apply, api_test::kApplies);
}

// uses-cert: stamp GOLD 93E5-C306-5FD2-D576
TEST(PresetApi, ASaveTakesASlotAndAShortName)
{
    Rig rig;
    expectWrites(rig, rig.save, api_test::kSaves);
}

// uses-cert: stamp GOLD B97A-1063-6A73-7030
TEST(PresetApi, AnEraseTakesASlot)
{
    Rig rig;
    expectWrites(rig, rig.erase, api_test::kErases);
}

// uses-cert: stamp GOLD DFFD-3C4A-C4C0-49A5
TEST(PresetApi, TheDefaultsTakeAnIdOrNull)
{
    Rig rig;
    expectWrites(rig, rig.defaults, api_test::kDefaults);
}

// uses-cert: stamp GOLD 334D-0D44-C930-6BE0
TEST(PresetApi, ABadRecallAsksNothing)
{
    Rig rig;
    expectRefused(rig, rig.apply, api_test::kBadIds);
}

// uses-cert: stamp GOLD 08EF-03AA-2691-7BC9
TEST(PresetApi, ABadSaveAsksNothing)
{
    Rig rig;
    expectRefused(rig, rig.save, api_test::kBadSaves);
}

// uses-cert: stamp GOLD 582B-35A9-089E-290C
TEST(PresetApi, ABadEraseAsksNothing)
{
    Rig rig;
    expectRefused(rig, rig.erase, api_test::kBadSlots);
}

// uses-cert: stamp GOLD EC75-3D9B-862A-D7A6
TEST(PresetApi, BadDefaultsAskNothing)
{
    Rig rig;
    expectRefused(rig, rig.defaults, api_test::kBadDefaults);
}

// uses-cert: stamp GOLD BB88-DABE-08FB-076A
TEST(PresetApi, AnEmptySlotIsNamedSo)
{
    Rig rig;
    rig.presets.failure = api::PortFailure::NotFound;

    const auto response = post(rig.apply, api_test::kApplies[0].body);

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"empty_slot"})");
}

// uses-cert: stamp GOLD DA46-0F2D-84BB-25C4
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

// uses-cert: stamp GOLD 03D2-FA3C-254D-FA86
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

// uses-cert: stamp GOLD 4E4E-DC30-A4DE-2D98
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
