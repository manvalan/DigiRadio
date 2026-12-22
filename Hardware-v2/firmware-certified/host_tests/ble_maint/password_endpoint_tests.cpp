// uses-cert: stamp-file GOLD 9F9D-6F0E-2112-0D18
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
// uses-cert: stamp GOLD 53FD-D38E-F95B-A4A1
void sendWrongCurrent(PasswordRig& rig, std::size_t times)
{
    for (std::size_t index = 0; index < times; ++index) {
        static_cast<void>(rig.post(bothBody(kSecond, kWrong)));
    }
}

}  // namespace

/// With no password stored, a valid one is stored and the answer says so.
// uses-cert: stamp GOLD FAD0-1D51-AA88-637B
TEST(BlePasswordEndpoint, FirstPasswordIsStored)
{
    PasswordRig rig;

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.storeLog.saves, 1U);
    EXPECT_TRUE(rig.store.held().has_value());
}

/// With a password stored, a request without the current one is a conflict.
// uses-cert: stamp GOLD 652B-ED96-9A1B-809E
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
// uses-cert: stamp GOLD BB87-9CFD-EE52-FF27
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
// uses-cert: stamp GOLD DAE9-4F9D-9B41-427A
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
// uses-cert: stamp GOLD 7097-E4F2-AEBF-1D20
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
// uses-cert: stamp GOLD CCE2-16C7-79B8-10B9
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
// uses-cert: stamp GOLD A529-12D6-747D-168C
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
// uses-cert: stamp GOLD 0240-33CC-9D21-4ACC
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
// uses-cert: stamp GOLD 40EB-D2C5-5D5A-F9F7
TEST(BlePasswordEndpoint, GetIsNotServed)
{
    PasswordRig rig;

    const auto response = rig.endpoint.handle(boot::HttpRequest{
        boot::HttpMethod::Get, ble_maint::kBlePasswordPath, {}});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(rig.storeLog.loads, 0U);
}

/// A failed save is an internal error and the old record stays.
// uses-cert: stamp GOLD 8C70-5B9B-975E-D23F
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
// uses-cert: stamp GOLD 1FAA-FE65-407A-DCA4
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
// uses-cert: stamp GOLD 3C80-3E69-FBAB-0E52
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
// uses-cert: stamp GOLD 29EA-747B-89D0-4675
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
// uses-cert: stamp GOLD 0124-1E8C-1670-A113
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
// uses-cert: stamp GOLD 2459-B910-218D-5C01
TEST(BlePasswordEndpoint, NewerRecordIsReplacedOnRequestAfterPowerOn)
{
    PasswordRig rig;
    rig.store.failLoadWith(ble_maint::StoreError::NewerVersion);

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.storeLog.saves, 1U);
}

/// A record that cannot be built is an internal error, and nothing is saved.
// uses-cert: stamp GOLD 5EE4-D1C2-320F-0C72
TEST(BlePasswordEndpoint, RandomFailureIsAnInternalError)
{
    PasswordRig rig;
    rig.crypto.random.fail();

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.storeLog.saves, 0U);
}

/// No answer holds any of the passwords of the request.
// uses-cert: stamp GOLD 2203-8B0F-137C-AFDC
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
// uses-cert: stamp GOLD CEAE-D24C-72FC-DFDA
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
// uses-cert: stamp GOLD 3129-C39A-B7D3-1C36
TEST(BlePasswordEndpoint, PutIsNotServed)
{
    PasswordRig rig;

    const auto response = rig.endpoint.handle(boot::HttpRequest{
        boot::HttpMethod::Put, ble_maint::kBlePasswordPath, {}});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(rig.storeLog.loads, 0U);
}

/// Changing the password of a version 2 record stores a version 3 one.
// uses-cert: stamp GOLD 2677-1C75-40F3-3AAA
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
