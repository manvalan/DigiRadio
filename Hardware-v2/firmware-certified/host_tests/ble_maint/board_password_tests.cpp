// uses-cert: stamp-file GOLD B870-69F1-D78B-9E66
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
// uses-cert: stamp GOLD C848-6358-F274-0CA0
void provision(PasswordRig& rig)
{
    ASSERT_EQ(rig.post(newOnlyBody(kFirst)).status, HttpStatus::Ok);
}

/// Expects the request to be refused as invalid, with nothing written.
// uses-cert: stamp GOLD EA7E-76FC-7E57-D8B1
void expectRefusedUnwritten(PasswordRig& rig, const std::string& password)
{
    const auto response = rig.post(newOnlyBody(password));

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(rig.storeLog.saves, 0U);
    EXPECT_EQ(rig.board.apSecret.script.writes, 0U);
    EXPECT_FALSE(rig.board.apSecret.held.has_value());
}

}  // namespace

// uses-cert: stamp GOLD 07A1-EB70-F44F-34C6
TEST(BoardPassword, OneRequestWritesBoth)
{
    PasswordRig rig;

    provision(rig);

    EXPECT_EQ(rig.storeLog.saves, 1U);
    EXPECT_TRUE(rig.store.held().has_value());
    EXPECT_EQ(rig.board.apSecret.held, kFirst);
}

// uses-cert: stamp GOLD 8E1E-CC0B-3753-A2D1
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

// uses-cert: stamp GOLD F67E-C88E-BBAB-BDE8
TEST(BoardPassword, AFailedRecordLeavesNoSecretOnANewBoard)
{
    PasswordRig rig;
    rig.store.failSaveWith(ble_maint::StoreError::WriteFailed);

    const auto response = rig.post(newOnlyBody(kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_FALSE(rig.store.held().has_value());
    EXPECT_FALSE(rig.board.apSecret.held.has_value());
}

// uses-cert: stamp GOLD 44B5-015F-9148-50DC
TEST(BoardPassword, AFailedRecordPutsTheOldSecretBack)
{
    PasswordRig rig;
    provision(rig);
    rig.store.failSaveWith(ble_maint::StoreError::WriteFailed);

    const auto response = rig.post(bothBody(kSecond, kFirst));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(rig.board.apSecret.held, kFirst);
}

// uses-cert: stamp GOLD 9062-ABD3-ED01-3FCD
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
// uses-cert: stamp GOLD 0675-96FF-B72A-8469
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
// uses-cert: stamp GOLD 3ED5-5C9F-2988-9D08
TEST(BoardPassword, AnInvalidStoredSecretIsRemovedOnRollback)
{
    PasswordRig rig;
    rig.board.apSecret.held = "short";
    rig.store.failSaveWith(ble_maint::StoreError::WriteFailed);

    static_cast<void>(rig.post(newOnlyBody(kFirst)));

    EXPECT_FALSE(rig.board.apSecret.held.has_value());
}

// uses-cert: stamp GOLD F4CC-BE95-43E4-B22C
TEST(BoardPassword, ElevenBytesAreRefused)
{
    PasswordRig rig;

    expectRefusedUnwritten(
        rig, std::string(ble_maint_test::kExpectedBoardMinBytes - 1, 'a'));
}

/// The maintenance password takes 64 bytes; the access point does not.
// uses-cert: stamp GOLD F8F0-03C0-8605-8024
TEST(BoardPassword, SixtyFourBytesAreRefused)
{
    PasswordRig rig;

    expectRefusedUnwritten(
        rig, std::string(ble_maint_test::kExpectedBoardMaxBytes + 1, 'a'));
}

// uses-cert: stamp GOLD 32A7-B067-08AA-A5D8
TEST(BoardPassword, SixtyThreeBytesAreTaken)
{
    PasswordRig rig;
    const std::string longest(ble_maint_test::kExpectedBoardMaxBytes, 'a');

    EXPECT_EQ(rig.post(newOnlyBody(longest)).status, HttpStatus::Ok);
    EXPECT_EQ(rig.board.apSecret.held, longest);
}

// uses-cert: stamp GOLD 023E-DF17-4EED-BE27
TEST(BoardPassword, AnUnprintableByteIsRefused)
{
    PasswordRig rig;

    expectRefusedUnwritten(rig, "fake-password-\x7F");
}

/// Neither an answer, whatever happens, nor the health member of the record
/// holds the password.
// uses-cert: stamp GOLD 7DC9-06EF-D477-EEC8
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
