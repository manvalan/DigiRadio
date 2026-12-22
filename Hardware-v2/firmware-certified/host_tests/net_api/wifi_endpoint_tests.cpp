// uses-cert: stamp-file GOLD 7347-D3FB-AFB1-59CD
/// @file
/// POST /api/wifi, /api/wifi/reset and /api/wifi/scan.

#include <gtest/gtest.h>

#include <string>

#include "api/long_constants.hpp"
#include "api/wifi_endpoints.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_wifi_ports.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using commands::CommandId;

constexpr char kGoodBody[] = R"({"ssid":"Casa","password":"segreta123"})";
constexpr char kSecretWord[] = "segreta";
constexpr char kSaved[] = R"({"status":"saved","reboot_in_sec":3})";
constexpr char kReset[] = R"({"status":"reset","reboot_in_sec":3})";

/// A refused provisioning body and its reason.
// uses-cert: stamp GOLD 8979-4DD5-2AB2-8F9E
struct BadBody {
    const char* body;
    const char* reason;
};

constexpr auto kBadBodies = std::to_array<BadBody>({
    {"", "invalid_json"},
    {"ssid", "invalid_json"},
    {"{}", "missing_field"},
    {R"({"password":"segreta123"})", "missing_field"},
    {R"({"ssid":""})", "invalid_ssid"},
    {R"({"ssid":7})", "invalid_ssid"},
    {R"({"ssid":"123456789012345678901234567890123"})", "invalid_ssid"},
    {R"({"ssid":"Casa","password":"segreta"})", "invalid_password"},
    {R"({"ssid":"Casa","password":12345678})", "invalid_password"},
});

/// The fakes and the three endpoints over them.
// uses-cert: stamp GOLD 70F3-ACCF-BC8F-C386
struct Rig {
    api_test::FakeWifiSetup setup;
    api_test::FakeWifiScan scanner;
    api_test::FakeRestartScheduler restart;
    api_test::FakeCommandGate gate;
    api::WifiProvisionEndpoint provision{setup, restart, gate};
    api::WifiResetEndpoint reset{setup, restart, gate};
    api::WifiScanEndpoint scan{scanner, gate};
};

// uses-cert: stamp GOLD 025F-BD6A-BA3F-BB7C
boot::HttpResponse post(boot::IEndpoint& endpoint, const std::string& body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

// uses-cert: stamp GOLD D0B3-FC2F-912D-9029
std::string errorBody(const char* reason)
{
    return std::string(R"({"status":"error","reason":")") + reason + R"("})";
}

// uses-cert: stamp GOLD 4CAC-5A61-C601-6091
api::WifiNetworkView networkOf(const char* ssid)
{
    return {ssid, core::Level<core::dBm>{api_test::kRssiDbm},
            api::WifiSecurity::Wpa2,
            *api::WifiChannel::make(api_test::kWifiChannel)};
}

}  // namespace

// uses-cert: stamp GOLD 619E-5870-3BA2-A85F
TEST(WifiProvision, StoresThenAsksTheRestartAndAnswersTheContract)
{
    Rig rig;

    const auto response = post(rig.provision, kGoodBody);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kSaved);
    EXPECT_EQ(rig.setup.calls.ssid, "Casa");
    EXPECT_EQ(rig.setup.calls.password, "segreta123");
    EXPECT_EQ(rig.restart.delays.size(), 1U);
    EXPECT_EQ(rig.restart.delays.front(), api_test::kRestartDelay);
    EXPECT_EQ(rig.gate.asked, CommandId::WifiSet);
}

// uses-cert: stamp GOLD E895-2091-B344-FA79
TEST(WifiProvision, AnAbsentPasswordIsAnOpenNetwork)
{
    Rig rig;

    const auto response = post(rig.provision, R"({"ssid":"Bar"})");

    EXPECT_EQ(response.body, kSaved);
    EXPECT_TRUE(rig.setup.calls.password.empty());
}

// uses-cert: stamp GOLD E669-C936-FBE4-F34E
TEST(WifiProvision, ABadBodyIsRefusedWithoutStoringNorEchoingIt)
{
    Rig rig;

    for (const BadBody& bad : kBadBodies) {
        const auto response = post(rig.provision, bad.body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << bad.body;
        EXPECT_EQ(response.body, errorBody(bad.reason)) << bad.body;
        EXPECT_EQ(response.body.find(kSecretWord), std::string::npos);
    }
    EXPECT_EQ(rig.setup.calls.stores, 0U);
    EXPECT_EQ(rig.restart.delays.size(), 0U);
}

// uses-cert: stamp GOLD 5014-D721-2417-A7D0
TEST(WifiProvision, AFailedStoreAsksNoRestart)
{
    Rig rig;
    rig.setup.failure = api::PortFailure::StoreFailed;

    const auto response = post(rig.provision, kGoodBody);

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, errorBody("store_failed"));
    EXPECT_EQ(rig.restart.delays.size(), 0U);
}

// uses-cert: stamp GOLD EDF8-381B-1A38-109F
TEST(WifiProvision, ARefusedRestartIsReported)
{
    Rig rig;
    rig.restart.failure = api::PortFailure::Busy;

    const auto response = post(rig.provision, kGoodBody);

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(response.body, errorBody("busy"));
}

// uses-cert: stamp GOLD 1A97-63B9-61D2-2AE2
TEST(WifiReset, ForgetsThenAsksTheRestart)
{
    Rig rig;

    const auto response = post(rig.reset, "{}");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kReset);
    EXPECT_EQ(rig.setup.calls.forgets, 1U);
    EXPECT_EQ(rig.restart.delays.size(), 1U);
    EXPECT_EQ(rig.gate.asked, CommandId::WifiForget);
}

// uses-cert: stamp GOLD 96A3-64BF-3A39-E696
TEST(WifiReset, AFailedForgetAsksNoRestart)
{
    Rig rig;
    rig.setup.failure = api::PortFailure::StoreFailed;

    const auto response = post(rig.reset, "{}");

    EXPECT_EQ(response.body, errorBody("store_failed"));
    EXPECT_EQ(rig.restart.delays.size(), 0U);
}

// uses-cert: stamp GOLD 0D4F-CAF2-5F7C-D06A
TEST(WifiEndpoints, ARefusedCommandAndAGetReachNoPort)
{
    Rig rig;
    for (boot::IEndpoint* endpoint :
         {static_cast<boot::IEndpoint*>(&rig.provision),
          static_cast<boot::IEndpoint*>(&rig.reset)}) {
        api_test::expectNotServed(*endpoint, HttpMethod::Get);
        rig.gate.answer = commands::Verdict::Denied;
        api_test::expectForbidden(post(*endpoint, kGoodBody));
        rig.gate.answer = commands::Verdict::Allowed;
    }

    EXPECT_EQ(rig.setup.calls.stores + rig.setup.calls.forgets, 0U);
    EXPECT_EQ(rig.restart.delays.size(), 0U);
}

// uses-cert: stamp GOLD 738F-F0AB-8287-DF62
TEST(WifiScan, RefusesAtOnceWithoutScanning)
{
    Rig rig;
    EXPECT_FALSE(rig.scan.refusal(requestOf(HttpMethod::Post)).has_value());
    EXPECT_EQ(rig.gate.asked, CommandId::NetworkRead);
    rig.gate.answer = commands::Verdict::Denied;

    const auto refused = rig.scan.refusal(requestOf(HttpMethod::Post));

    ASSERT_TRUE(refused.has_value());
    api_test::expectForbidden(*refused);
    EXPECT_EQ(rig.scanner.deadlines.size(), 0U);
}

// uses-cert: stamp GOLD 00D9-BF4E-C4FE-9969
TEST(WifiScan, AnswersTheNetworksWithTheLegacyMembers)
{
    Rig rig;
    rig.scanner.report.networks = {networkOf("Casa \"1\"")};

    const auto response = rig.scan.complete(requestOf(HttpMethod::Post));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"networks":[{"ssid":"Casa \"1\"","rssi_dbm":-48,)"
              R"("auth":"wpa2","channel":6}]})");
    EXPECT_EQ(rig.scanner.deadlines.front(), api::kWifiScanDeadline);
}

// uses-cert: stamp GOLD 5372-7F46-FB14-C049
TEST(WifiScan, AFailedScanIsScanFailedAndABusyOneIsBusy)
{
    Rig rig;
    rig.scanner.failure = api::PortFailure::Timeout;
    const auto failed = rig.scan.complete(requestOf(HttpMethod::Post));
    rig.scanner.failure = api::PortFailure::Busy;

    const auto busy = rig.scan.complete(requestOf(HttpMethod::Post));

    EXPECT_EQ(failed.status, HttpStatus::InternalError);
    EXPECT_EQ(failed.body, errorBody("scan_failed"));
    EXPECT_EQ(busy.status, HttpStatus::Conflict);
    EXPECT_EQ(busy.body, errorBody("busy"));
}

// uses-cert: stamp GOLD 2A50-804E-9B67-4B01
TEST(WifiScan, EverySecurityHasItsLegacyWord)
{
    constexpr auto kWords = std::to_array<const char*>(
        {"open", "wep", "wpa", "wpa2", "wpa_wpa2", "wpa2_enterprise", "wpa3",
         "wpa2_wpa3", "wapi", "unknown"});
    Rig rig;
    for (std::size_t index = 0; index < kWords.size(); ++index) {
        auto network = networkOf("a");
        network.security = static_cast<api::WifiSecurity>(index);
        rig.scanner.report.networks = {network};

        const auto body = rig.scan.complete(requestOf(HttpMethod::Post)).body;

        EXPECT_NE(body.find(std::string("\"auth\":\"") + kWords[index] + '"'),
                  std::string::npos) << body;
    }
}
