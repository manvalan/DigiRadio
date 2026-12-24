// uses-cert: stamp-file GOLD 89EF-9E17-473F-792A
/// @file
/// Host tests of the command router of the maintenance BLE: the filter decides
/// which command reaches which endpoint, and a denied command reaches none.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "ble_maint/ble_command_router.hpp"
#include "router_test_constants.hpp"

namespace {

using boot::HttpMethod;
using boot::HttpStatus;
using commands::CommandId;

/// What the fake endpoints saw: calls, and the last request.
// uses-cert: stamp GOLD 8794-0FE1-2012-06F1
struct EndpointLog {
    /// Requests that reached any endpoint.
    std::size_t calls = 0;
    /// Method of the last request.
    HttpMethod method = HttpMethod::Get;
    /// Body of the last request.
    std::string body;
};

/// Endpoint that logs the request and answers with its own name.
// uses-cert: stamp GOLD 7F4C-BAAE-0F20-EE83
class NamedEndpoint final : public boot::IEndpoint {
public:
    /// Answers with the name; writes what it saw in the log.
    // uses-cert: stamp GOLD BBB8-55C6-26FD-A285
    NamedEndpoint(std::string name, EndpointLog& log)
        : name_(std::move(name)), log_(log)
    {
    }

    /// Logs the request and answers 200 with the name.
    // uses-cert: stamp GOLD 6182-9D06-2E23-00F5
    boot::HttpResponse handle(const boot::HttpRequest& request) override
    {
        ++log_.calls;
        log_.method = request.method;
        log_.body = request.body;
        return boot::HttpResponse{HttpStatus::Ok, name_};
    }

private:
    std::string name_;
    EndpointLog& log_;
};

/// Commands the BLE channel must refuse.
constexpr std::array kDenied = {
    CommandId::Ota,         CommandId::ConfirmImage,
    CommandId::WriteSlot,   CommandId::EraseNvs,
    CommandId::WriteEeprom, CommandId::WriteExternalFlash,
    CommandId::AnalogOn,     CommandId::GrantConfirmConsent,
};

/// Fixture: a router over five named endpoints.
// uses-cert: stamp GOLD 36AC-03B0-2561-BD3D
class RouterFixture : public ::testing::Test {
protected:
    EndpointLog log_;
    NamedEndpoint status_{"status", log_};
    NamedEndpoint wifiSet_{"wifi-set", log_};
    NamedEndpoint safeRestart_{"safe-restart", log_};
    NamedEndpoint btStatus_{"bt-status", log_};
    NamedEndpoint btPair_{"bt-pair", log_};
    ble_maint::BleCommandRouter router_{ble_maint::BleEndpoints{
        status_, wifiSet_, safeRestart_, {&btStatus_, &btPair_}}};
};

}  // namespace

/// Status reaches the status endpoint as a GET.
// uses-cert: stamp GOLD 2C3A-CB01-4BD5-0126
TEST_F(RouterFixture, StatusIsAGetOnTheStatusEndpoint)
{
    const auto response = router_.run(CommandId::Status, {});

    EXPECT_EQ(response.body, "status");
    EXPECT_EQ(log_.method, HttpMethod::Get);
}

/// Wi-Fi settings and the safe restart are POSTs with the body unchanged.
// uses-cert: stamp GOLD 7FED-38F2-6D6A-E69B
TEST_F(RouterFixture, WifiSetAndSafeRestartArePosts)
{
    EXPECT_EQ(router_.run(CommandId::WifiSet, "payload").body, "wifi-set");
    EXPECT_EQ(log_.method, HttpMethod::Post);
    EXPECT_EQ(log_.body, "payload");
    EXPECT_EQ(router_.run(CommandId::SafeRestart, {}).body, "safe-restart");
    EXPECT_EQ(log_.method, HttpMethod::Post);
}

/// Every command that writes slots, images, NVS or chips is forbidden and
/// reaches no endpoint.
// uses-cert: stamp GOLD 8B79-5E89-CC47-16BC
TEST_F(RouterFixture, DeniedCommandsReachNoEndpoint)
{
    for (const CommandId id : kDenied) {
        EXPECT_EQ(router_.run(id, "payload").status, HttpStatus::Forbidden);
    }
    EXPECT_EQ(log_.calls, 0U);
}

/// A command id the registry does not know is forbidden too.
// uses-cert: stamp GOLD 146B-2ADE-375C-57CA
TEST_F(RouterFixture, UnknownCommandIsForbidden)
{
    const auto unknown =
        static_cast<CommandId>(ble_maint_test::kUnknownCommandId);

    EXPECT_EQ(router_.run(unknown, {}).status, HttpStatus::Forbidden);
    EXPECT_EQ(log_.calls, 0U);
}

/// Diag has no endpoint yet: the answer says so and nothing runs.
// uses-cert: stamp GOLD 3F34-EA69-CE99-622C
TEST_F(RouterFixture, DiagIsNotAvailableYet)
{
    EXPECT_EQ(router_.run(CommandId::Diag, {}).status, HttpStatus::NotFound);
    EXPECT_EQ(log_.calls, 0U);
}

/// bt-status is a GET and bt-pair a POST, each on its own endpoint.
// uses-cert: stamp GOLD 4EB3-5B63-77DA-A721
TEST_F(RouterFixture, BluetoothCommandsReachTheirEndpoints)
{
    EXPECT_EQ(router_.run(CommandId::BtStatus, {}).body, "bt-status");
    EXPECT_EQ(log_.method, HttpMethod::Get);
    EXPECT_EQ(router_.run(CommandId::BtPair, {}).body, "bt-pair");
    EXPECT_EQ(log_.method, HttpMethod::Post);
}

/// Without the Bluetooth composed, its commands answer that nothing serves
/// them.
// uses-cert: stamp GOLD DE9D-D8FC-0B43-5394
TEST_F(RouterFixture, BluetoothCommandsNotComposedAreNotServed)
{
    ble_maint::BleCommandRouter router{
        ble_maint::BleEndpoints{status_, wifiSet_, safeRestart_}};

    EXPECT_EQ(router.run(CommandId::BtStatus, {}).status,
              HttpStatus::NotFound);
    EXPECT_EQ(router.run(CommandId::BtPair, {}).status, HttpStatus::NotFound);
    EXPECT_EQ(log_.calls, 0U);
}
