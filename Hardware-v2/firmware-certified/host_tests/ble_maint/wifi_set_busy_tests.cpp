// uses-cert: stamp-file GOLD 1724-9A26-D01F-C3B5
/// @file
/// Host tests of wifi-set with the flash busy: during an upload and while the
/// recovery installer works nothing is stored.

#include <cstddef>
#include <expected>
#include <string>

#include <gtest/gtest.h>

#include "api/json_keys.hpp"
#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/router_constants.hpp"
#include "ble_maint/wifi_set_endpoint.hpp"
#include "gate_rig.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/install_lock.hpp"

namespace {

using boot::HttpStatus;

/// A request with plainly fake values.
constexpr char kRequest[] =
    R"({"ssid":"test-ssid","password":"fake-pass-for-tests"})";

/// The whole answer of a request refused for the busy flash.
constexpr char kBusyAnswer[] = R"({"error":"busy"})";

/// An update state that the test sets.
// uses-cert: stamp GOLD 4CF3-61A5-38C4-5F75
class UpdateFlag final : public boot::IOtaState {
public:
    /// True while the test says an upload runs.
    bool running = false;

    /// What the test set.
    // uses-cert: stamp GOLD 5D6B-A07F-BA25-8188
    bool inProgress() const override { return running; }
};

/// Sink that counts the saves.
// uses-cert: stamp GOLD 0AAE-902E-A9E0-D803
class CountingSink final : public boot::IWifiCredentialSink {
public:
    /// Saves that were asked for.
    std::size_t saves = 0;

    /// Counts the save.
    // uses-cert: stamp GOLD 3E2A-BD96-A338-EBF9
    std::expected<void, boot::CredError> save(
        const boot::WifiCredentials&) override
    {
        ++saves;
        return {};
    }
};

/// The flash of the board: its two writers and what tells that it is busy.
// uses-cert: stamp GOLD DD60-010C-EB0A-F141
struct Flash {
    UpdateFlag update;
    platform_test::FakePowerDomain power;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{power.gate, claim};
    recovery_shell::FlashBusyState busy{update, claim};
};

/// Fixture: the endpoint over the flash of the board.
// uses-cert: stamp GOLD 44AE-0449-0C15-4AF1
class WifiSetBusy : public ::testing::Test {
protected:
    /// A POST of a valid request.
    // uses-cert: stamp GOLD BE96-1CE6-86B1-4D4B
    boot::HttpResponse post()
    {
        return endpoint_.handle({boot::HttpMethod::Post, {}, kRequest});
    }

    /// Checks that a valid request is refused and stores nothing.
    // uses-cert: stamp GOLD D770-886B-7594-92B4
    void expectRefused(const boot::HttpResponse& response) const
    {
        EXPECT_EQ(response.status, HttpStatus::Conflict);
        EXPECT_EQ(response.body, kBusyAnswer);
        EXPECT_EQ(sink_.saves, 0U);
    }

    Flash flash_;
    CountingSink sink_;
    ble_maint::WifiSetEndpoint endpoint_{sink_, flash_.busy};
};

}  // namespace

/// An upload in progress refuses the credentials.
// uses-cert: stamp GOLD 5DEF-60F9-6379-4154
TEST_F(WifiSetBusy, AnUploadRefusesTheCredentials)
{
    flash_.update.running = true;

    expectRefused(post());
}

/// The installer is at work from its download, which holds no slot.
// uses-cert: stamp GOLD D01E-A22A-6FAF-AED6
TEST_F(WifiSetBusy, TheDownloadOfTheInstallerRefusesTheCredentials)
{
    flash_.lock.announce();

    expectRefused(post());
}

/// The installer that holds the slot refuses them too.
// uses-cert: stamp GOLD 13E1-4556-B17A-973D
TEST_F(WifiSetBusy, TheClaimOfTheInstallerRefusesTheCredentials)
{
    flash_.lock.take();

    expectRefused(post());
}

/// At rest the credentials are stored, also after the installer has ended.
// uses-cert: stamp GOLD 737C-70BB-D171-D9EF
TEST_F(WifiSetBusy, AtRestTheCredentialsAreStored)
{
    flash_.lock.take();
    flash_.lock.release();

    const auto response = post();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"stored"})");
    EXPECT_EQ(sink_.saves, 1U);
}

/// As over HTTP, a body that is not a request is a bad request even while the
/// flash is busy.
// uses-cert: stamp GOLD 165D-378F-A488-1B2B
TEST_F(WifiSetBusy, ABadBodyIsABadRequestWhileBusy)
{
    flash_.update.running = true;

    const auto response =
        endpoint_.handle({boot::HttpMethod::Post, {}, "not json"});

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(sink_.saves, 0U);
}

/// The command of the BLE channel is refused through the router.
// uses-cert: stamp GOLD E4F3-5D61-49A8-8498
TEST_F(WifiSetBusy, TheBleCommandIsRefused)
{
    ble_maint::BleCommandRouter router{
        ble_maint::BleEndpoints{endpoint_, endpoint_, endpoint_}};
    flash_.lock.take();

    expectRefused(router.run(commands::CommandId::WifiSet, kRequest));
}

/// The app reads the same code over BLE and over HTTP.
// uses-cert: stamp GOLD E8F0-1D29-788D-97A8
TEST(WifiSetBusyCode, IsTheOneOfTheHttpAnswers)
{
    EXPECT_EQ(std::string_view(ble_maint::kErrorBusy), api::tokens::kBusy);
}
