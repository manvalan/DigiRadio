// uses-cert: stamp-file GOLD 95FC-50A3-EDA6-35E9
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
constexpr char kSaved[] = R"({"status":"saved","reboot_in_sec":0})";
constexpr char kReset[] = R"({"status":"reset","reboot_in_sec":0})";

/// A refused provisioning body and its reason.
// uses-cert: stamp GOLD 6716-5B1A-F288-B38A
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
// uses-cert: stamp GOLD A0D1-ECA9-5934-06B6
struct Rig {
    api_test::FakeWifiSetup setup;
    api_test::FakeWifiScan scanner;
    api_test::FakeCommandGate gate;
    api::WifiProvisionEndpoint provision{setup, gate};
    api::WifiResetEndpoint reset{setup, gate};
    api::WifiScanEndpoint scan{scanner, gate};
};

// uses-cert: stamp GOLD B112-F783-7223-E9D2
boot::HttpResponse post(boot::IEndpoint& endpoint, const std::string& body)
{
    return endpoint.handle(requestOf(HttpMethod::Post, body));
}

// uses-cert: stamp GOLD 2252-2CAA-C5C1-8AE8
std::string errorBody(const char* reason)
{
    return std::string(R"({"status":"error","reason":")") + reason + R"("})";
}

// uses-cert: stamp GOLD 1612-275C-8B93-797E
api::WifiNetworkView networkOf(const char* ssid)
{
    return {ssid, core::Level<core::dBm>{api_test::kRssiDbm},
            api::WifiSecurity::Wpa2,
            *api::WifiChannel::make(api_test::kWifiChannel)};
}

}  // namespace

// uses-cert: stamp GOLD 042A-A898-7902-B9C6
TEST(WifiProvision, StoresWithoutRestartingAndAnswersTheContract)
{
    Rig rig;

    const auto response = post(rig.provision, kGoodBody);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kSaved);
    EXPECT_EQ(rig.setup.calls.ssid, "Casa");
    EXPECT_EQ(rig.setup.calls.password, "segreta123");
    EXPECT_EQ(rig.setup.calls.stores, 1U);
    EXPECT_EQ(rig.gate.asked, CommandId::WifiSet);
}

// uses-cert: stamp GOLD 5056-C9A8-48BF-D6C0
TEST(WifiProvision, AnAbsentPasswordIsAnOpenNetwork)
{
    Rig rig;

    const auto response = post(rig.provision, R"({"ssid":"Bar"})");

    EXPECT_EQ(response.body, kSaved);
    EXPECT_TRUE(rig.setup.calls.password.empty());
}

// uses-cert: stamp GOLD 0DAD-AD7F-2265-2B37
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
}

// uses-cert: stamp GOLD B73F-20F9-A6CD-4184
TEST(WifiProvision, AFailedStoreIsReported)
{
    Rig rig;
    rig.setup.failure = api::PortFailure::StoreFailed;

    const auto response = post(rig.provision, kGoodBody);

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, errorBody("store_failed"));
}

// uses-cert: stamp GOLD 14C4-D69B-515A-A1B4
TEST(WifiReset, ForgetsWithoutRestarting)
{
    Rig rig;

    const auto response = post(rig.reset, "{}");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kReset);
    EXPECT_EQ(rig.setup.calls.forgets, 1U);
    EXPECT_EQ(rig.gate.asked, CommandId::WifiForget);
}

// uses-cert: stamp GOLD AF55-ED82-8577-AFD2
TEST(WifiReset, AFailedForgetIsReported)
{
    Rig rig;
    rig.setup.failure = api::PortFailure::StoreFailed;

    const auto response = post(rig.reset, "{}");

    EXPECT_EQ(response.body, errorBody("store_failed"));
}

// uses-cert: stamp GOLD EE40-1ACC-DD69-EBBE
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
}

// uses-cert: stamp GOLD 1C06-3F74-946D-1C21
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

// uses-cert: stamp GOLD 40B8-5A37-A693-86AD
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

// uses-cert: stamp GOLD 39BE-5BDC-5FCA-763F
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

// uses-cert: stamp GOLD 5B8A-8C19-2146-88F3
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
