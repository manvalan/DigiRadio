// uses-cert: stamp-file GOLD 85B1-402F-9B62-0E40
/// @file
/// Host tests of the password endpoint: who may set or change the
/// maintenance password over Wi-Fi, and what the board answers.

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "password_body.hpp"
#include "password_endpoint_rig.hpp"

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
// uses-cert: stamp GOLD A165-A4EF-59DC-D2DC
TEST(BlePasswordEndpoint, TheWaitEnds)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait);
    rig.clock.setMs(ble_maint::kBleBaseWaitMs);

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
}

/// A success forgets the failures: the tolerance starts over.
// uses-cert: stamp GOLD 0E4E-0C73-31AC-327C
TEST(BlePasswordEndpoint, SuccessClearsTheFailures)
{
    PasswordRig rig;
    rig.installPassword(kFirst);
    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait - 1);
    static_cast<void>(rig.post(bothBody(kSecond, kFirst)));

    sendWrongCurrent(rig, ble_maint::kBleFailuresBeforeWait - 1);

    EXPECT_EQ(rig.guard.waitMs(0), 0U);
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

/// A corrupt record protects nothing: the password can be set again.
// uses-cert: stamp GOLD 7E26-9326-6A4D-72F6
TEST(BlePasswordEndpoint, CorruptRecordCanBeReplaced)
{
    PasswordRig rig;
    rig.store.failLoadWith(ble_maint::StoreError::Corrupt);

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
