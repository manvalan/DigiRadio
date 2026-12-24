// uses-cert: stamp-file GOLD CC55-2279-4D10-DE29
/// @file
/// Host tests of the password of the board: one request writes the record of
/// the maintenance link and the access point secret, both or neither.

#include <string>

#include <gtest/gtest.h>

#include "ble_maint/password_endpoint_constants.hpp"
#include "ble_maint/record_health_section.hpp"
#include "password_body.hpp"
#include "password_endpoint_rig.hpp"
#include "password_test_constants.hpp"

namespace {

using boot::ApSecretError;
using boot::HttpStatus;
using ble_maint_test::bothBody;
using ble_maint_test::newOnlyBody;
using ble_maint_test::PasswordRig;

/// Valid, plainly fake passwords.
constexpr char kFirst[] = "fake-first-password";
constexpr char kSecond[] = "fake-second-password";

/// A rig whose board already has the first password in both records.
// uses-cert: stamp GOLD 2D75-62E5-6B62-2290
void provision(PasswordRig& rig)
{
    ASSERT_EQ(rig.post(newOnlyBody(kFirst)).status, HttpStatus::Ok);
}

/// Expects the request to be refused as invalid, with nothing written.
// uses-cert: stamp GOLD 4EE5-471D-F7C2-C2DD
void expectRefusedUnwritten(PasswordRig& rig, const std::string& password)
{
    const auto response = rig.post(newOnlyBody(password));

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(rig.storeLog.saves, 0U);
    EXPECT_EQ(rig.board.apSecret.script.writes, 0U);
    EXPECT_FALSE(rig.board.apSecret.held.has_value());
}

}  // namespace

// uses-cert: stamp GOLD DB86-3269-273F-3DDC
TEST(BoardPassword, OneRequestWritesBoth)
{
    PasswordRig rig;

    provision(rig);

    EXPECT_EQ(rig.storeLog.saves, 1U);
    EXPECT_TRUE(rig.store.held().has_value());
    EXPECT_EQ(rig.board.apSecret.held, kFirst);
}

// uses-cert: stamp GOLD 688E-E4CD-E1EB-8AE8
TEST(BoardPassword, AChangeReplacesBoth)
{
    PasswordRig rig;
    provision(rig);
    const auto before = rig.store.held()->serialize();

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_NE(rig.store.held()->serialize(), before);
    EXPECT_EQ(rig.board.apSecret.held, kSecond);
}

// uses-cert: stamp GOLD 437A-9521-27C7-D021
TEST(BoardPassword, AFailedRecordLeavesNoSecretOnANewBoard)
{
    PasswordRig rig;
    rig.store.failSaveWith(ble_maint::StoreError::WriteFailed);

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_FALSE(rig.store.held().has_value());
    EXPECT_FALSE(rig.board.apSecret.held.has_value());
}

// uses-cert: stamp GOLD E5A3-DD8D-B2B0-1C30
TEST(BoardPassword, AFailedRecordPutsTheOldSecretBack)
{
    PasswordRig rig;
    provision(rig);
    rig.store.failSaveWith(ble_maint::StoreError::WriteFailed);

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.board.apSecret.held, kFirst);
}

// uses-cert: stamp GOLD B6C9-50BD-E401-DCBA
TEST(BoardPassword, AFailedSecretLeavesTheRecordAlone)
{
    PasswordRig rig;
    provision(rig);
    const auto before = rig.store.held()->serialize();
    rig.board.apSecret.script.savesFail = true;

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.storeLog.saves, 1U);
    EXPECT_EQ(rig.store.held()->serialize(), before);
    EXPECT_EQ(rig.board.apSecret.held, kFirst);
}

/// Without knowing what to put back, nothing is written at all.
// uses-cert: stamp GOLD 2A36-5275-6A96-E5DD
TEST(BoardPassword, AnUnreadableSecretStoreStopsBeforeAnyWrite)
{
    PasswordRig rig;
    rig.board.apSecret.script.readFailure = ApSecretError::StoreUnavailable;

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.storeLog.saves, 0U);
    EXPECT_EQ(rig.board.apSecret.script.writes, 0U);
}

/// A stored secret that breaks the rules is replaced; if the record then
/// fails, it is removed rather than kept.
// uses-cert: stamp GOLD 2E77-6B03-9EE8-8315
TEST(BoardPassword, AnInvalidStoredSecretIsRemovedOnRollback)
{
    PasswordRig rig;
    rig.board.apSecret.held = "short";
    rig.store.failSaveWith(ble_maint::StoreError::WriteFailed);

    static_cast<void>(rig.post(newOnlyBody(kFirst)));

    EXPECT_FALSE(rig.board.apSecret.held.has_value());
}

// uses-cert: stamp GOLD 64D8-7E4C-82D3-EB86
TEST(BoardPassword, ElevenBytesAreRefused)
{
    PasswordRig rig;

    expectRefusedUnwritten(
        rig, std::string(ble_maint_test::kExpectedBoardMinBytes - 1, 'a'));
}

/// The maintenance password takes 64 bytes; the access point does not.
// uses-cert: stamp GOLD 7056-D3CE-8280-6822
TEST(BoardPassword, SixtyFourBytesAreRefused)
{
    PasswordRig rig;

    expectRefusedUnwritten(
        rig, std::string(ble_maint_test::kExpectedBoardMaxBytes + 1, 'a'));
}

// uses-cert: stamp GOLD 338B-F80D-220E-01CD
TEST(BoardPassword, SixtyThreeBytesAreTaken)
{
    PasswordRig rig;
    const std::string longest(ble_maint_test::kExpectedBoardMaxBytes, 'a');

    EXPECT_EQ(rig.post(newOnlyBody(longest)).status, HttpStatus::Ok);
    EXPECT_EQ(rig.board.apSecret.held, longest);
}

// uses-cert: stamp GOLD 96B2-BECA-8BDF-765E
TEST(BoardPassword, AnUnprintableByteIsRefused)
{
    PasswordRig rig;

    expectRefusedUnwritten(rig, "fake-password-\x7F");
}

/// Neither an answer, whatever happens, nor the health member of the record
/// holds the password.
// uses-cert: stamp GOLD AFC9-43F4-7B1F-85F4
TEST(BoardPassword, NeitherAnswersNorHealthHoldThePassword)
{
    PasswordRig rig;
    rig.board.apSecret.script.savesFail = true;
    std::string seen = rig.post(newOnlyBody(kFirst)).body;
    seen += rig.post(newOnlyBody(kFirst)).body;
    ble_maint::RecordHealthSection section;
    section.note(rig.store.load());
    if (const auto value = section.renderValue()) {
        seen += value->text();
    }

    EXPECT_EQ(seen.find(kFirst), std::string::npos);
}
