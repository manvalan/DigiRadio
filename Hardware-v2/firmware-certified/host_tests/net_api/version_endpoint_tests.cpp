// uses-cert: stamp-file GOLD 6AB8-F9A3-93E0-511E
/// @file
/// GET /api/system/version over fake ports.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/route_features.hpp"
#include "api/version_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_running_image.hpp"

namespace {

using api::PortDomain;
using api::PortFailure;
using boot::HttpMethod;

/// The features of every route table, as the answer lists them.
constexpr std::string_view kFeatureList =
    R"("features":["tuner","stations","audio","diag","analog","wifi",)"
    R"("system","timer","clock","radio_tools","dsp","bluetooth","speaker",)"
    R"("page",)"
    R"("update","battery"],)";

/// The slot members while both are confirmed and the original not yet found.
constexpr std::string_view kUnsearchedSlots =
    R"("boot_slot":"ota_0","slots":[)"
    R"({"name":"ota_0","state":"valid","original":false},)"
    R"({"name":"ota_1","state":"valid","original":false}],)"
    R"("safe_sha256":null})";

/// The members of the trial while the image is confirmed.
const std::string kNoTrial =
    R"("trial_audio_s":null,"trial_required_s":3600,"checks_pending":[],)";

/// The member with the ELF digest, information only.
const std::string kElf =
    R"("elf_sha256":"0102030000000000000000000000000000000000)"
    R"(000000000000000000000000",)";

/// The member that names the safe access point.
const std::string kSafeAp = R"("safe_ap":"DigiRadio-SAFE-0A9F",)";

/// The members of the copy of the home network while nothing was tried.
constexpr std::string_view kNotTried =
    R"("safe_network":"not_copied","safe_network_reason":"not_tried",)";

/// The features of a composition with every route group.
const api::ComposedFeatures kEveryGroup{api::kRouteGroups};

/// The ports an update waits for, and the trial.
// uses-cert: stamp GOLD 0087-6533-2018-BD94
struct UpdateFakes {
    /// The release site.
    api_test::FakeSiteApprovalStatus site;
    /// The copy of the home network.
    api_test::FakeSafeNetworkStatus safeNetwork;
    /// The trial.
    api_test::FakeTrialProgress trial;
};

// uses-cert: stamp GOLD F09B-FA18-58D9-8B0F
struct Rig {
    api_test::FlashFakes flash;
    api_test::FakeStationAddress station;
    api_test::FakeCommandGate gate;
    api_test::FakeSafeApName safeAp;
    UpdateFakes update;
    api::VersionEndpoint endpoint{
        {flash.ports(), station, gate, safeAp,
         update.trial,
         {update.site, update.safeNetwork}, kEveryGroup}};

    // uses-cert: stamp GOLD CB1E-A972-0BB4-9DAD
    boot::HttpResponse get()
    {
        return endpoint.handle(api_test::requestOf(HttpMethod::Get));
    }
};

// uses-cert: stamp GOLD 430B-09AA-FCFF-3DB1
std::string bodyWith(const std::string& middle,
                     const std::string& progress = kNoTrial,
                     std::string_view site = "not_checked")
{
    return R"({"board":"digiradio-v2","project":"digiradio_certified",)"
           R"("version":"1.2.0","sha256":")" +
           std::string(api_test::kDigestHex) + "\"," + kElf + middle + kSafeAp +
           progress + R"("site_approval":")" + std::string(site) + "\"," +
           std::string(kNotTried) + std::string(kFeatureList) +
           std::string(kUnsearchedSlots);
}

}  // namespace

// uses-cert: stamp GOLD 6A27-C147-B77C-D46B
TEST(VersionEndpoint, AnswersTheContractBody)
{
    Rig rig;

    const auto response = rig.get();

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_0","trial":false,)"
                       R"("ip":"192.168.1.20",)"));
    EXPECT_EQ(rig.gate.asked, commands::CommandId::Status);
}

// uses-cert: stamp GOLD 296A-DD28-795E-7BCA
TEST(VersionEndpoint, SaysTheSlotAndTheTrial)
{
    Rig rig;
    rig.flash.image.answer->slot = api::BootSlot::Ota1;
    rig.flash.image.answer->trial = api::TrialState::Trial;

    const auto response = rig.get();

    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_1","trial":true,)"
                       R"("ip":"192.168.1.20",)",
                       R"("trial_audio_s":300,"trial_required_s":3600,)"
                       R"("checks_pending":["tuner","wifi"],)"));
}

// uses-cert: stamp GOLD F0A9-215A-0307-E6DB
TEST(VersionEndpoint, AnUnknownAddressIsNull)
{
    Rig rig;
    rig.station.answer = std::nullopt;

    const auto response = rig.get();

    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_0","trial":false,"ip":null,)"));
}

// uses-cert: stamp GOLD C832-B0A4-E7B1-96D1
TEST(VersionEndpoint, AConfirmedImageDoesNotAskTheTrial)
{
    Rig rig;
    rig.update.trial.answer = std::unexpected(PortFailure::Unavailable);

    EXPECT_EQ(rig.get().status, boot::HttpStatus::Ok);
    EXPECT_EQ(rig.update.trial.reads.count, 0U);
}

// uses-cert: stamp GOLD A222-9694-281A-3FDD
TEST(VersionEndpoint, AFailedTrialOrAccessPointAnswersItsFailure)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        Rig trial;
        trial.flash.image.answer->trial = api::TrialState::Trial;
        trial.update.trial.answer = std::unexpected(failure);
        Rig safeAp;
        safeAp.safeAp.answer = std::unexpected(failure);

        api_test::expectFailure(trial.get(), PortDomain::System, failure);
        api_test::expectFailure(safeAp.get(), PortDomain::System, failure);
    }
}

// uses-cert: stamp GOLD 75DD-4D3C-3185-5499
TEST(VersionEndpoint, AFailedPortAnswersItsFailure)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        Rig image;
        image.flash.image.answer = std::unexpected(failure);
        Rig station;
        station.station.answer = std::unexpected(failure);

        api_test::expectFailure(image.get(), PortDomain::System, failure);
        api_test::expectFailure(station.get(), PortDomain::System, failure);
    }
}

// uses-cert: stamp GOLD 8095-0BAA-F491-EB4D
TEST(VersionEndpoint, ADeniedCommandReachesNoPort)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    EXPECT_EQ(rig.flash.image.reads.count, 0U);
    EXPECT_EQ(rig.station.reads.count, 0U);
}

// uses-cert: stamp GOLD FCAA-3E52-4659-F320
TEST(VersionEndpoint, OnlyGetIsServed)
{
    Rig rig;

    for (const HttpMethod method :
         {HttpMethod::Post, HttpMethod::Put, HttpMethod::Delete}) {
        api_test::expectNotServed(rig.endpoint, method);
    }
    EXPECT_EQ(rig.flash.image.reads.count, 0U);
}

// uses-cert: stamp GOLD D406-1B77-2969-BCF8
TEST(VersionEndpoint, SaysWhatTheSiteAnswered)
{
    using api::SiteApprovalOutcome;
    const std::pair<SiteApprovalOutcome, std::string_view> rows[] = {
        {SiteApprovalOutcome::NotChecked, "not_checked"},
        {SiteApprovalOutcome::Approved, "approved"},
        {SiteApprovalOutcome::NotListed, "not_listed"},
        {SiteApprovalOutcome::SiteUnreachable, "unreachable"},
        {SiteApprovalOutcome::ManifestInvalid, "invalid"}};

    for (const auto& [outcome, word] : rows) {
        Rig rig;
        rig.update.site.answer = outcome;

        EXPECT_EQ(rig.get().body,
                  bodyWith(R"("slot":"ota_0","trial":false,)"
                           R"("ip":"192.168.1.20",)",
                           kNoTrial, word));
    }
}

// uses-cert: stamp GOLD 599F-6078-EBB9-AFCF
TEST(VersionEndpoint, ListsOnlyTheGroupsTheCompositionRegistered)
{
    Rig rig;
    api::ComposedFeatures composed;
    const api::UpdateStatusPorts update{rig.update.site,
                                        rig.update.safeNetwork};
    api::VersionEndpoint endpoint{
        {rig.flash.ports(), rig.station,
         rig.gate, rig.safeAp, rig.update.trial, update, composed}};
    const std::array<api::RouteGroup, 1> page{
        {{api::Feature::Page, api::kRootPageRoutes}}};
    composed.add(page);

    const auto response =
        endpoint.handle(api_test::requestOf(HttpMethod::Get));

    EXPECT_NE(response.body.find(R"("features":["page"],)"),
              std::string::npos);
    EXPECT_EQ(response.body.find(R"("bluetooth")"), std::string::npos);
}

// uses-cert: stamp GOLD 46AF-D9DE-A201-E7A8
TEST(VersionEndpoint, SaysWhetherTheHomeNetworkIsInTheSafeImage)
{
    Rig rig;
    rig.update.safeNetwork.answer = api::SafeNetworkState::Copied;

    EXPECT_NE(rig.get().body.find(
                  R"("safe_network":"copied","safe_network_reason":null,)"),
              std::string::npos);
}

// uses-cert: stamp GOLD FB8D-EA5E-D898-CDE7
TEST(VersionEndpoint, SaysWhyTheHomeNetworkIsNotInTheSafeImage)
{
    using api::SafeNetworkState;
    const std::pair<SafeNetworkState, std::string_view> rows[] = {
        {SafeNetworkState::NotTried, "not_tried"},
        {SafeNetworkState::SsidTooLong, "ssid_too_long"},
        {SafeNetworkState::KeyIsHex64, "key_is_hex64"},
        {SafeNetworkState::StoreFailed, "store_failed"},
        {SafeNetworkState::ValueNotCopyable, "value_not_copyable"}};

    for (const auto& [state, reason] : rows) {
        Rig rig;
        rig.update.safeNetwork.answer = state;
        const std::string members =
            std::string{R"("safe_network":"not_copied",)"} +
            R"("safe_network_reason":")" + std::string{reason} + R"(",)";

        EXPECT_NE(rig.get().body.find(members), std::string::npos) << members;
    }
}

// uses-cert: stamp GOLD AF8E-A226-E678-7F6A
TEST(VersionEndpoint, TheStandInNeverSaysCopied)
{
    const api::NoSafeNetworkCopy standIn;

    EXPECT_EQ(standIn.state(), api::SafeNetworkState::NotTried);
}

// uses-cert: stamp GOLD B2F2-B3B3-3B8B-4BF0
TEST(VersionEndpoint, SaysWhichSlotHoldsTheOriginalAndItsDigest)
{
    Rig rig;
    rig.flash.original.answer.origins[1] = boot::SlotOrigin::Original;
    rig.flash.original.answer.digest =
        api::ImageDigest::fromHex(api_test::kOtherDigestHex)->digest();

    const std::string expected =
        std::string{R"("boot_slot":"ota_0","slots":[)"} +
        R"({"name":"ota_0","state":"valid","original":false},)" +
        R"({"name":"ota_1","state":"valid","original":true}],)" +
        R"("safe_sha256":")" + std::string{api_test::kOtherDigestHex} +
        R"("})";

    EXPECT_NE(rig.get().body.find(expected), std::string::npos);
}

// uses-cert: stamp GOLD FF33-B2E0-C3DC-BA7C
TEST(VersionEndpoint, NamesEveryStateAndAFailedReadIsNull)
{
    using boot::SlotState;
    const std::pair<std::optional<SlotState>, std::string_view> rows[] = {
        {SlotState::New, R"("new")"},
        {SlotState::Pending, R"("pending")"},
        {SlotState::Valid, R"("valid")"},
        {SlotState::Invalid, R"("invalid")"},
        {SlotState::Aborted, R"("aborted")"},
        {SlotState::Undefined, R"("undefined")"},
        {std::nullopt, "null"}};

    for (const auto& [state, word] : rows) {
        Rig rig;
        rig.flash.states.states[1] = state;
        const std::string member = R"({"name":"ota_1","state":)" +
                                   std::string{word} + R"(,"original")";

        EXPECT_NE(rig.get().body.find(member), std::string::npos) << member;
    }
}

// uses-cert: stamp GOLD D218-58FF-742C-7560
TEST(VersionEndpoint, NamesTheBootSlotOrNull)
{
    Rig rig;
    rig.flash.states.boot =
        core::SlotIndex::fixed(core::Id<core::SlotTag>{1});
    EXPECT_NE(rig.get().body.find(R"("boot_slot":"ota_1",)"),
              std::string::npos);

    rig.flash.states.boot.reset();

    EXPECT_NE(rig.get().body.find(R"("boot_slot":null,)"),
              std::string::npos);
}
