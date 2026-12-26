// uses-cert: stamp-file GOLD 0157-6CCD-3267-4029
/// @file
/// Host tests of the password endpoint with the flash busy: during an upload
/// and while the recovery installer works nothing is stored, and the guard is
/// left as it was.

#include <string>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "ble_maint/ble_constants.hpp"
#include "gate_rig.hpp"
#include "password_body.hpp"
#include "password_endpoint_rig.hpp"
#include "password_test_constants.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/install_lock.hpp"

namespace {

using boot::HttpStatus;
using ble_maint_test::bothBody;
using ble_maint_test::newOnlyBody;

/// Valid, plainly fake passwords.
constexpr char kFirst[] = "fake-first-password";
constexpr char kSecond[] = "fake-second-password";
constexpr char kWrong[] = "fake-wrong-password";

/// The whole answer of a request refused for the busy flash.
constexpr char kBusyAnswer[] = R"({"error":"busy"})";

/// The flash of the board: its two writers and what tells that it is busy.
// uses-cert: stamp GOLD 6089-FFF7-2799-BA18
struct Flash {
    setup_ap_test::FakeUpdateState update;
    platform_test::FakePowerDomain power;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{power.gate, claim};
    recovery_shell::FlashBusyState busy{update, claim};
};

/// Fixture: the endpoint over the parts of the rig and the flash of the board.
// uses-cert: stamp GOLD 9A71-C7FE-7B83-2EC4
class PasswordBusy : public ::testing::Test {
protected:
    /// Sends a POST with the body.
    // uses-cert: stamp GOLD D4BF-2B76-98BA-2E49
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint_.handle(boot::HttpRequest{
            boot::HttpMethod::Post, ble_maint::kBlePasswordPath, body});
    }

    /// Sends the wrong current password the given number of times.
    // uses-cert: stamp GOLD B4A2-CCFC-4CA7-2C7B
    void sendWrongCurrent(std::size_t times)
    {
        for (std::size_t index = 0; index < times; ++index) {
            static_cast<void>(post(bothBody(kSecond, kWrong)));
        }
    }

    /// The time the guard says to wait at the start of the clock.
    // uses-cert: stamp GOLD D52D-BF2E-F7D4-E818
    core::Delay<core::ms> waitNow() const
    {
        return rig_.guard.remainingWait(
            test_time::at(core::Delay<core::ms>{0}));
    }

    /// Checks the busy answer, with neither record nor secret written.
    // uses-cert: stamp GOLD 68A9-8EB0-930F-8CA5
    void expectRefused(const boot::HttpResponse& response) const
    {
        EXPECT_EQ(response.status, HttpStatus::Conflict);
        EXPECT_EQ(response.body, kBusyAnswer);
        EXPECT_EQ(rig_.storeLog.saves, 0U);
        EXPECT_EQ(rig_.board.apSecret.script.writes, 0U);
    }

    ble_maint_test::PasswordRig rig_;
    Flash flash_;
    ble_maint::BlePasswordEndpoint endpoint_{
        ble_maint::PasswordEndpointParts{
            rig_.store, rig_.board.writer, rig_.crypto.factory,
            rig_.crypto.check, rig_.guard, rig_.time.presence,
            rig_.time.clock},
        flash_.busy};
};

}  // namespace

/// An upload in progress refuses the first password, before any of the work
/// of building its record.
// uses-cert: stamp GOLD F238-B9C9-714E-28F9
TEST_F(PasswordBusy, AnUploadRefusesTheFirstPassword)
{
    flash_.update.begin();

    expectRefused(post(newOnlyBody(kFirst)));
    EXPECT_EQ(rig_.crypto.hasherLog.calls, 0U);
}

/// A change of password is refused too, and the old record stays.
// uses-cert: stamp GOLD FE2F-431C-E029-F746
TEST_F(PasswordBusy, AnUploadRefusesAChangeOfPassword)
{
    rig_.installPassword(kFirst);
    const auto before = rig_.store.held()->serialize();
    flash_.update.begin();

    expectRefused(post(bothBody(kSecond, kFirst)));
    EXPECT_EQ(rig_.store.held()->serialize(), before);
}

/// The installer is at work from its download, which holds no slot.
// uses-cert: stamp GOLD B35C-FCFD-18A1-2FF8
TEST_F(PasswordBusy, TheDownloadOfTheInstallerRefusesThePassword)
{
    flash_.lock.announce();

    expectRefused(post(newOnlyBody(kFirst)));
}

/// The installer that holds the slot refuses it too.
// uses-cert: stamp GOLD C1E2-26D3-12D0-1A52
TEST_F(PasswordBusy, TheClaimOfTheInstallerRefusesThePassword)
{
    flash_.lock.take();

    expectRefused(post(newOnlyBody(kFirst)));
}

/// At rest the password is stored, also after the installer has ended.
// uses-cert: stamp GOLD D9B2-799A-9AA4-546C
TEST_F(PasswordBusy, AtRestThePasswordIsStored)
{
    flash_.lock.take();
    flash_.lock.release();

    const auto response = post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig_.storeLog.saves, 1U);
    EXPECT_EQ(rig_.board.apSecret.script.writes, 1U);
}

/// A busy answer neither counts a failure nor forgets the ones counted, and
/// the same request is stored once the flash is free.
// uses-cert: stamp GOLD 7A73-EB19-642E-24ED
TEST_F(PasswordBusy, ABusyAnswerLeavesTheGuardAsItWas)
{
    rig_.installPassword(kFirst);
    sendWrongCurrent(ble_maint::kBleFailuresBeforeWait - 1);
    flash_.lock.announce();

    expectRefused(post(bothBody(kSecond, kFirst)));
    EXPECT_EQ(waitNow(), core::Delay<core::ms>{0});
    sendWrongCurrent(1);
    EXPECT_EQ(waitNow(), ble_maint::kBleBaseWait);
    flash_.lock.withdraw();
    rig_.time.clock.setUptime(ble_maint::kBleBaseWait);
    EXPECT_EQ(post(bothBody(kSecond, kFirst)).status, HttpStatus::Ok);
}

/// As at rest, a request that is not valid is a bad request while the flash
/// is busy: a broken body, and a password the access point does not take.
// uses-cert: stamp GOLD 8A9E-1636-779C-CD3D
TEST_F(PasswordBusy, AnInvalidRequestIsABadRequestWhileBusy)
{
    flash_.lock.take();
    const std::string tooLong(ble_maint_test::kExpectedBoardMaxBytes + 1, 'a');

    EXPECT_EQ(post("not json").status, HttpStatus::BadRequest);
    EXPECT_EQ(post(newOnlyBody(tooLong)).status, HttpStatus::BadRequest);
    EXPECT_EQ(rig_.storeLog.saves, 0U);
}

/// A wrong current password is forbidden and counted while the flash is busy
/// as at rest: the busy flash opens no way to guess for free.
// uses-cert: stamp GOLD 877F-B365-7CBC-B14D
TEST_F(PasswordBusy, AWrongCurrentPasswordIsCountedWhileBusy)
{
    rig_.installPassword(kFirst);
    flash_.lock.take();

    sendWrongCurrent(ble_maint::kBleFailuresBeforeWait - 1);
    EXPECT_EQ(post(bothBody(kSecond, kWrong)).status, HttpStatus::Forbidden);
    EXPECT_EQ(post(bothBody(kSecond, kFirst)).status,
              HttpStatus::TooManyRequests);
}
