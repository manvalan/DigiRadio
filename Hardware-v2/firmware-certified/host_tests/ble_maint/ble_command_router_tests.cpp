// uses-cert: stamp-file GOLD 4B42-D1E2-F48E-881F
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
// uses-cert: stamp GOLD 4584-BA15-2768-BE7A
struct EndpointLog {
    /// Requests that reached any endpoint.
    std::size_t calls = 0;
    /// Method of the last request.
    HttpMethod method = HttpMethod::Get;
    /// Body of the last request.
    std::string body;
};

/// Endpoint that logs the request and answers with its own name.
// uses-cert: stamp GOLD C301-55FF-E726-9E55
class NamedEndpoint final : public boot::IEndpoint {
public:
    /// Answers with the name; writes what it saw in the log.
    // uses-cert: stamp GOLD EB9D-5C7A-4D84-E42E
    NamedEndpoint(std::string name, EndpointLog& log)
        : name_(std::move(name)), log_(log)
    {
    }

    /// Logs the request and answers 200 with the name.
    // uses-cert: stamp GOLD 071A-021B-95DA-EADB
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

/// Fixture: a router over three named endpoints.
// uses-cert: stamp GOLD 4D84-07F3-8C30-518E
class RouterFixture : public ::testing::Test {
protected:
    EndpointLog log_;
    NamedEndpoint status_{"status", log_};
    NamedEndpoint wifiSet_{"wifi-set", log_};
    NamedEndpoint safeRestart_{"safe-restart", log_};
    ble_maint::BleCommandRouter router_{
        ble_maint::BleEndpoints{status_, wifiSet_, safeRestart_}};
};

}  // namespace

/// Status reaches the status endpoint as a GET.
// uses-cert: stamp GOLD B82A-D3F9-A741-AE13
TEST_F(RouterFixture, StatusIsAGetOnTheStatusEndpoint)
{
    const auto response = router_.run(CommandId::Status, {});

    EXPECT_EQ(response.body, "status");
    EXPECT_EQ(log_.method, HttpMethod::Get);
}

/// Wi-Fi settings and the safe restart are POSTs with the body unchanged.
// uses-cert: stamp GOLD EFC7-3B19-A6AA-EB86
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
// uses-cert: stamp GOLD 57E6-4B1B-6512-F45C
TEST_F(RouterFixture, DeniedCommandsReachNoEndpoint)
{
    for (const CommandId id : kDenied) {
        EXPECT_EQ(router_.run(id, "payload").status, HttpStatus::Forbidden);
    }
    EXPECT_EQ(log_.calls, 0U);
}

/// A command id the registry does not know is forbidden too.
// uses-cert: stamp GOLD 341C-8A8A-B0F5-5A42
TEST_F(RouterFixture, UnknownCommandIsForbidden)
{
    const auto unknown =
        static_cast<CommandId>(ble_maint_test::kUnknownCommandId);

    EXPECT_EQ(router_.run(unknown, {}).status, HttpStatus::Forbidden);
    EXPECT_EQ(log_.calls, 0U);
}

/// Diag has no endpoint yet: the answer says so and nothing runs.
// uses-cert: stamp GOLD C877-542C-3E4E-2E0D
TEST_F(RouterFixture, DiagIsNotAvailableYet)
{
    EXPECT_EQ(router_.run(CommandId::Diag, {}).status, HttpStatus::NotFound);
    EXPECT_EQ(log_.calls, 0U);
}
