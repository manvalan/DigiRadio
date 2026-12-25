// uses-cert: stamp-file GOLD 755B-F6D9-7298-24DC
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
    R"("update","battery","electrical"]})";

/// The members of the trial while the image is confirmed.
const std::string kNoTrial =
    R"("trial_audio_s":null,"trial_required_s":3600,"checks_pending":[],)"
    R"("trial_waiting":null,)";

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

/// The ports an update waits for.
// uses-cert: stamp GOLD 3814-11F4-11F8-5E5A
struct UpdateFakes {
    /// The release site.
    api_test::FakeSiteApprovalStatus site;
    /// The copy of the home network.
    api_test::FakeSafeNetworkStatus safeNetwork;
};

// uses-cert: stamp GOLD 5B7D-8A05-4AED-E2B9
struct Rig {
    api_test::FakeRunningImage image;
    api_test::FakeStationAddress station;
    api_test::FakeCommandGate gate;
    api_test::FakeSafeApName safeAp;
    api_test::FakeTrialProgress trial;
    UpdateFakes update;
    api::VersionEndpoint endpoint{
        {image, station, gate, safeAp, trial,
         {update.site, update.safeNetwork}, kEveryGroup}};

    // uses-cert: stamp GOLD BF2B-F2E8-F69C-B2EB
    boot::HttpResponse get()
    {
        return endpoint.handle(api_test::requestOf(HttpMethod::Get));
    }
};

// uses-cert: stamp GOLD A19C-FF78-B568-43C3
std::string bodyWith(const std::string& middle,
                     const std::string& progress = kNoTrial,
                     std::string_view site = "not_checked")
{
    return R"({"board":"digiradio-v2","project":"digiradio_certified",)"
           R"("version":"1.2.0","sha256":")" +
           std::string(api_test::kDigestHex) + "\"," + kElf + middle + kSafeAp +
           progress + R"("site_approval":")" + std::string(site) + "\"," +
           std::string(kNotTried) + std::string(kFeatureList);
}

}  // namespace

// uses-cert: stamp GOLD CF5C-CD75-EAB0-1135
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

// uses-cert: stamp GOLD AE70-0F31-0EFF-BA7F
TEST(VersionEndpoint, SaysTheSlotAndTheTrial)
{
    Rig rig;
    rig.image.answer->slot = api::BootSlot::Ota1;
    rig.image.answer->trial = api::TrialState::Trial;

    const auto response = rig.get();

    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_1","trial":true,)"
                       R"("ip":"192.168.1.20",)",
                       R"("trial_audio_s":300,"trial_required_s":3600,)"
                       R"("checks_pending":["tuner","wifi"],)"
                       R"("trial_waiting":"listening",)"));
}

// uses-cert: stamp GOLD A5EF-4028-EF55-2F8E
TEST(VersionEndpoint, AnUnknownAddressIsNull)
{
    Rig rig;
    rig.station.answer = std::nullopt;

    const auto response = rig.get();

    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_0","trial":false,"ip":null,)"));
}

// uses-cert: stamp GOLD AEB7-068B-9B84-DB2B
TEST(VersionEndpoint, AConfirmedImageDoesNotAskTheTrial)
{
    Rig rig;
    rig.trial.answer = std::unexpected(PortFailure::Unavailable);

    EXPECT_EQ(rig.get().status, boot::HttpStatus::Ok);
    EXPECT_EQ(rig.trial.reads.count, 0U);
}

// uses-cert: stamp GOLD 7BE2-FA71-6F39-E08D
TEST(VersionEndpoint, AFailedTrialOrAccessPointAnswersItsFailure)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        Rig trial;
        trial.image.answer->trial = api::TrialState::Trial;
        trial.trial.answer = std::unexpected(failure);
        Rig safeAp;
        safeAp.safeAp.answer = std::unexpected(failure);

        api_test::expectFailure(trial.get(), PortDomain::System, failure);
        api_test::expectFailure(safeAp.get(), PortDomain::System, failure);
    }
}

// uses-cert: stamp GOLD 4B1B-A11F-216D-0DD8
TEST(VersionEndpoint, AFailedPortAnswersItsFailure)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        Rig image;
        image.image.answer = std::unexpected(failure);
        Rig station;
        station.station.answer = std::unexpected(failure);

        api_test::expectFailure(image.get(), PortDomain::System, failure);
        api_test::expectFailure(station.get(), PortDomain::System, failure);
    }
}

// uses-cert: stamp GOLD 1B88-F8F9-5826-E534
TEST(VersionEndpoint, ADeniedCommandReachesNoPort)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    EXPECT_EQ(rig.image.reads.count, 0U);
    EXPECT_EQ(rig.station.reads.count, 0U);
}

// uses-cert: stamp GOLD 1A9D-A14C-8360-447D
TEST(VersionEndpoint, OnlyGetIsServed)
{
    Rig rig;

    for (const HttpMethod method :
         {HttpMethod::Post, HttpMethod::Put, HttpMethod::Delete}) {
        api_test::expectNotServed(rig.endpoint, method);
    }
    EXPECT_EQ(rig.image.reads.count, 0U);
}

// uses-cert: stamp GOLD 7C87-5E2D-FF7B-B42A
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

// uses-cert: stamp GOLD ABD5-4D36-A3D4-F608
TEST(VersionEndpoint, ListsOnlyTheGroupsTheCompositionRegistered)
{
    Rig rig;
    api::ComposedFeatures composed;
    const api::UpdateStatusPorts update{rig.update.site,
                                        rig.update.safeNetwork};
    api::VersionEndpoint endpoint{{rig.image, rig.station, rig.gate,
                                   rig.safeAp, rig.trial, update,
                                   composed}};
    const std::array<api::RouteGroup, 1> page{
        {{api::Feature::Page, api::kRootPageRoutes}}};
    composed.add(page);

    const auto response =
        endpoint.handle(api_test::requestOf(HttpMethod::Get));

    EXPECT_NE(response.body.find(R"("features":["page"]})"),
              std::string::npos);
    EXPECT_EQ(response.body.find(R"("bluetooth")"), std::string::npos);
}

// uses-cert: stamp GOLD 593A-2DA2-B667-FEDE
TEST(VersionEndpoint, SaysWhetherTheHomeNetworkIsInTheSafeImage)
{
    Rig rig;
    rig.update.safeNetwork.answer = api::SafeNetworkState::Copied;

    EXPECT_NE(rig.get().body.find(
                  R"("safe_network":"copied","safe_network_reason":null,)"),
              std::string::npos);
}

// uses-cert: stamp GOLD 3BA5-795E-1CE0-10E6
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

// uses-cert: stamp GOLD F1F6-9C2C-1B06-BEEE
TEST(VersionEndpoint, TheStandInNeverSaysCopied)
{
    const api::NoSafeNetworkCopy standIn;

    EXPECT_EQ(standIn.state(), api::SafeNetworkState::NotTried);
}
