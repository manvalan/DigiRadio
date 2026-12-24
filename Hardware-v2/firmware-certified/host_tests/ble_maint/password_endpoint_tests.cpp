// uses-cert: stamp-file GOLD 522E-E562-1569-D9BA
/// @file
/// Host tests of the password endpoint: who may set or change the
/// maintenance password over Wi-Fi, and what the board answers.

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "password_body.hpp"
#include "password_test_constants.hpp"
#include "ble_maint/password_endpoint_constants.hpp"
#include "password_endpoint_rig.hpp"
#include "../instant_at.hpp"

namespace {

using boot::HttpStatus;
using ble_maint_test::bothBody;
using ble_maint_test::newOnlyBody;
using ble_maint_test::PasswordRig;

/// Valid, plainly fake passwords.
constexpr char kFirst[] = "fake-first-password";
constexpr char kSecond[] = "fake-second-password";
constexpr char kWrong[] = "fake-wrong-password";

/// Sends the wrong current password the given number of times.
// uses-cert: stamp GOLD 90EB-3E7F-3286-EC7A
void sendWrongCurrent(PasswordRig& rig, std::size_t times)
{
    for (std::size_t index = 0; index < times; ++index) {
        static_cast<void>(rig.post(bothBody(kSecond, kWrong)));
    }
}

}  // namespace

/// With no password stored, a valid one is stored and the answer says so.
// uses-cert: stamp GOLD 54A6-DDBB-9DB0-9793
TEST(BlePasswordEndpoint, FirstPasswordIsStored)
{
    PasswordRig rig;

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.storeLog.saves, 1U);
    EXPECT_TRUE(rig.store.held().has_value());
}

/// With a password stored, a request without the current one is a conflict.
// uses-cert: stamp GOLD 7B36-B482-9C25-8E08
TEST(BlePasswordEndpoint, PasswordAlreadySetNeedsTheCurrentOne)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    const auto hashes = rig.crypto.hasherLog.calls;

    const auto response = rig.post(newOnlyBody(kSecond));

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_EQ(rig.storeLog.saves, 0U);
    EXPECT_EQ(rig.crypto.hasherLog.calls, hashes);
}

/// The right current password replaces the record with a new one.
// uses-cert: stamp GOLD ECE8-BE58-5412-59B2
TEST(BlePasswordEndpoint, CorrectCurrentReplacesTheRecord)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    const auto before = rig.store.held()->serialize();

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.storeLog.saves, 1U);
    EXPECT_NE(rig.store.held()->serialize(), before);
}

/// A wrong current password is forbidden, nothing is stored and the guard
/// counts the failure.
// uses-cert: stamp GOLD 775D-4646-494E-8AE7
TEST(BlePasswordEndpoint, WrongCurrentIsForbidden)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    const auto before = rig.store.held()->serialize();

    const auto response = rig.post(bothBody(kSecond, kWrong));

    EXPECT_EQ(response.status, HttpStatus::Forbidden);
    EXPECT_EQ(rig.storeLog.saves, 0U);
    EXPECT_EQ(rig.store.held()->serialize(), before);
}

/// After the tolerated failures the endpoint makes the client wait and does
/// not even compare the password it was given, not the right one either.
// uses-cert: stamp GOLD 1E83-9362-5EE0-AAE3
TEST(BlePasswordEndpoint, RepeatedFailuresMakeTheClientWait)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait);
    const auto comparisons = rig.crypto.hasherLog.calls;

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::TooManyRequests);
    EXPECT_EQ(rig.crypto.hasherLog.calls, comparisons);
    EXPECT_EQ(rig.storeLog.saves, 0U);
}

/// Once the wait has passed, the right current password is accepted.
// uses-cert: stamp GOLD 9BA3-EB59-D98D-90C1
TEST(BlePasswordEndpoint, TheWaitEnds)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait);
    rig.time.clock.setUptime(ble_maint::kBleBaseWait);

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
}

/// A success forgets the failures: the tolerance starts over.
// uses-cert: stamp GOLD 94CC-837C-1864-A990
TEST(BlePasswordEndpoint, SuccessClearsTheFailures)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait - 1);
    static_cast<void>(rig.post(bothBody(kSecond, kFirst)));

    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait - 1);

    EXPECT_EQ(rig.guard.remainingWait(test_time::at(core::Delay<core::ms>{0})),
              core::Delay<core::ms>{0});
}

/// A password that breaks the rules, or a body that is not a request, is a
/// bad request and changes nothing.
// uses-cert: stamp GOLD F4DE-E609-CB69-C504
TEST(BlePasswordEndpoint, BadBodiesAreBadRequests)
{
    PasswordRig rig;

    EXPECT_EQ(rig.post(newOnlyBody("short")).status, HttpStatus::BadRequest);
    EXPECT_EQ(rig.post("not json").status, HttpStatus::BadRequest);
    EXPECT_EQ(rig.post("{\"current\":\"fake-wrong-password\"}").status,
              HttpStatus::BadRequest);
    EXPECT_EQ(rig.storeLog.saves, 0U);
}

/// Only POST is served.
// uses-cert: stamp GOLD 7AB3-A98D-F28A-2648
TEST(BlePasswordEndpoint, GetIsNotServed)
{
    PasswordRig rig;

    const auto response = rig.endpoint.handle(boot::HttpRequest{
        boot::HttpMethod::Get, ble_maint::kBlePasswordPath, {}});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(rig.storeLog.loads, 0U);
}

/// A failed save is an internal error and the old record stays.
// uses-cert: stamp GOLD 7DCA-2AD8-3FC4-2A10
TEST(BlePasswordEndpoint, FailedSaveKeepsTheOldRecord)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    const auto before = rig.store.held()->serialize();
    rig.store.failSaveWith(ble_maint::StoreError::WriteFailed);

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.store.held()->serialize(), before);
}

/// A store that cannot be read is an internal error, and nothing is saved.
// uses-cert: stamp GOLD 7EE6-9736-76E0-26A8
TEST(BlePasswordEndpoint, UnreadableStoreIsAnInternalError)
{
    PasswordRig rig;
    rig.store.failLoadWith(ble_maint::StoreError::ReadFailed);

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.storeLog.saves, 0U);
}

/// A corrupt record is replaced only with someone at the board: right after
/// a power-on.
// uses-cert: stamp GOLD 69A8-E4B2-8D16-D042
TEST(BlePasswordEndpoint, CorruptRecordIsReplacedAfterPowerOn)
{
    PasswordRig rig;
    rig.store.failLoadWith(ble_maint::StoreError::Corrupt);

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.storeLog.saves, 1U);
}

/// Outside the window, or after another kind of reset, a corrupt record is a
/// conflict and nothing is saved.
// uses-cert: stamp GOLD 0787-BF46-3C69-504D
TEST(BlePasswordEndpoint, CorruptRecordIsRefusedWithNobodyAtTheBoard)
{
    PasswordRig rig;
    rig.store.failLoadWith(ble_maint::StoreError::Corrupt);
    rig.time.clock.setUptime(ble_maint::kRecoveryWindow);
    EXPECT_EQ(rig.post(newOnlyBody(kFirst)).status, HttpStatus::Conflict);

    rig.time.clock.setUptime(core::Delay<core::ms>{0});
    rig.time.resets.setKind(boot::ResetKind::Software);
    EXPECT_EQ(rig.post(newOnlyBody(kFirst)).status, HttpStatus::Conflict);
    EXPECT_EQ(rig.storeLog.saves, 0U);
}

/// A newer record is not overwritten on a mere request: the answer names it.
// uses-cert: stamp GOLD 52E5-3D1A-4FAD-DD5A
TEST(BlePasswordEndpoint, NewerRecordIsRefusedWithNobodyAtTheBoard)
{
    PasswordRig rig;
    rig.store.failLoadWith(ble_maint::StoreError::NewerVersion);
    rig.time.resets.setKind(boot::ResetKind::Software);

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::Conflict);
    EXPECT_NE(response.body.find(ble_maint::kErrorRecordNewer),
              std::string::npos);
    EXPECT_EQ(rig.storeLog.saves, 0U);
}

/// The explicit path that replaces a corrupt record replaces a newer one too:
/// a request with someone at the board.
// uses-cert: stamp GOLD FB50-B19C-F057-DD8D
TEST(BlePasswordEndpoint, NewerRecordIsReplacedOnRequestAfterPowerOn)
{
    PasswordRig rig;
    rig.store.failLoadWith(ble_maint::StoreError::NewerVersion);

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.storeLog.saves, 1U);
}

/// A record that cannot be built is an internal error, and nothing is saved.
// uses-cert: stamp GOLD 2B50-7275-1F2A-2B12
TEST(BlePasswordEndpoint, RandomFailureIsAnInternalError)
{
    PasswordRig rig;
    rig.crypto.random.fail();

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.storeLog.saves, 0U);
}

/// No answer holds any of the passwords of the request.
// uses-cert: stamp GOLD 7B73-B92B-3A63-BC05
TEST(BlePasswordEndpoint, NoAnswerHoldsAPassword)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    const std::string answers =
        rig.post(newOnlyBody(kSecond)).body +
        rig.post(bothBody(kSecond, kWrong)).body +
        rig.post(bothBody(kSecond, kFirst)).body +
        rig.post(newOnlyBody("short")).body;

    for (const std::string_view secret : {kFirst, kSecond, kWrong}) {
        EXPECT_EQ(answers.find(secret), std::string::npos);
    }
}

/// The wait is kept on a clock that does not wrap: past 32 bits of uptime the
/// client waits the base wait, not days.
// uses-cert: stamp GOLD AAE0-A539-4639-BC55
TEST(BlePasswordEndpoint, TheWaitHoldsBeyond32BitsOfUptime)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    rig.time.clock.setUptime(ble_maint_test::kBeyond32BitUptime);
    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait);

    rig.time.clock.setUptime(ble_maint_test::kBeyond32BitUptime +
                    ble_maint::kBleBaseWait -
                    core::Delay<core::ms>{1});
    EXPECT_EQ(rig.post(bothBody(kSecond, kFirst)).status,
              HttpStatus::TooManyRequests);
    rig.time.clock.setUptime(ble_maint_test::kBeyond32BitUptime +
                    ble_maint::kBleBaseWait);
    EXPECT_EQ(rig.post(bothBody(kSecond, kFirst)).status, HttpStatus::Ok);
}

/// A PUT does not even read the stored record.
// uses-cert: stamp GOLD 1B78-217A-1896-5C4D
TEST(BlePasswordEndpoint, PutIsNotServed)
{
    PasswordRig rig;

    const auto response = rig.endpoint.handle(boot::HttpRequest{
        boot::HttpMethod::Put, ble_maint::kBlePasswordPath, {}});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(rig.storeLog.loads, 0U);
}

/// Changing the password of a version 2 record stores a version 3 one.
// uses-cert: stamp GOLD 016A-FB35-78D8-C84A
TEST(BlePasswordEndpoint, ChangingALegacyPasswordWritesVersionThree)
{
    PasswordRig rig;
    rig.store.hold(ble_maint::PasswordRecord::parse(
                       ble_maint_test::kLegacyRecord)
                       .value());

    const auto response = rig.post(bothBody(
        kSecond, ble_maint_test::kLegacyPassword));

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    const auto stored = rig.store.load();
    ASSERT_TRUE(stored.has_value() && stored->has_value());
    EXPECT_EQ((*stored)->serialize().front(), ble_maint::kRecordVersion);
    EXPECT_NE((*stored)->hash().salt,
              ble_maint::PasswordRecord::parse(ble_maint_test::kLegacyRecord)
                  .value()
                  .hash()
                  .salt);
}
