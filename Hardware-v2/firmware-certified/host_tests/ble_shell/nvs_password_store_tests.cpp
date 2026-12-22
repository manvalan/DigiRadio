// uses-cert: stamp-file GOLD 0A45-E162-B16D-D30D
/// @file
/// Host tests of the password record store over the fake NVS: a missing record
/// is nothing, a corrupt one is an error and is never touched, a failed save
/// leaves the old record.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/password_record.hpp"
#include "ble_shell/nvs_password_store.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "fake_esp_nvs_api.hpp"
#include "password_test_constants.hpp"
#include "shell_test_constants.hpp"

namespace {

using ble_maint::PasswordRecord;
using ble_maint::StoreError;

/// Name the fake stores the record under.
// uses-cert: stamp GOLD FC4F-7AB6-FFF5-3A23
std::string recordKey()
{
    return std::string(boot_shell::kBleMaintNamespace) + "/" +
           ble_shell::kPasswordRecordKey;
}

/// A valid record with the given fill byte in its verifier.
// uses-cert: stamp GOLD CBB8-8195-CEAF-E103
PasswordRecord recordFilledWith(std::uint8_t fill)
{
    const std::array<std::uint8_t, ble_maint::kSrpSaltBytes> salt{};
    const std::vector<std::uint8_t> verifier(ble_maint::kSrpSaltBytes, fill);
    ble_maint::PasswordHash hash{{}, {},
                                 ble_maint::kDefaultPbkdf2Iterations};
    return PasswordRecord::make(salt, verifier, hash).value();
}

}  // namespace

/// Fixture: a store over the fake NVS.
// uses-cert: stamp GOLD 5312-15A5-D7A0-E48D
class PasswordStoreFixture : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kBleMaintNamespace};
    ble_shell::NvsPasswordStore store_{blobs_};
};

// uses-cert: stamp GOLD 0852-8256-6186-6187
TEST_F(PasswordStoreFixture, NothingStoredLoadsAsNothing)
{
    const auto loaded = store_.load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_FALSE(loaded->has_value());
}

// uses-cert: stamp GOLD 14DB-EA71-1BA3-77A8
TEST_F(PasswordStoreFixture, ASavedRecordLoadsBackIdentical)
{
    const PasswordRecord record =
        recordFilledWith(ble_maint_test::kSrpVerifierFill);
    ASSERT_TRUE(store_.save(record).has_value());

    const auto loaded = store_.load();

    ASSERT_TRUE(loaded.has_value());
    ASSERT_TRUE(loaded->has_value());
    EXPECT_EQ((*loaded)->serialize(), record.serialize());
}

// uses-cert: stamp GOLD EAF4-F868-E7EE-41D0
TEST_F(PasswordStoreFixture, ACorruptRecordIsAnErrorAndIsNeverTouched)
{
    auto blob = recordFilledWith(ble_maint_test::kSrpVerifierFill).serialize();
    blob.front() ^= ble_maint_test::kOneBitMask;
    nvs_.state.blobs.values[recordKey()] = blob;
    const int writesBefore = nvs_.state.counts.writes;

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::Corrupt);
    EXPECT_EQ(nvs_.state.counts.writes, writesBefore);
    EXPECT_EQ(nvs_.state.blobs.values[recordKey()], blob);
}

// uses-cert: stamp GOLD AA79-2C0C-7D2D-D4C9
TEST_F(PasswordStoreFixture, ABlobLargerThanAnyRecordIsCorrupt)
{
    nvs_.state.blobs.values[recordKey()] =
        std::vector<std::uint8_t>(ble_maint::kRecordMaxBytes + 1, 1);

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::Corrupt);
}

// uses-cert: stamp GOLD 43D8-6441-50EA-89AD
TEST_F(PasswordStoreFixture, ARecordOfALaterVersionIsNewerAndNeverTouched)
{
    auto blob = recordFilledWith(ble_maint_test::kSrpVerifierFill).serialize();
    blob.front() = ble_maint::kRecordVersion + 1;
    nvs_.state.blobs.values[recordKey()] = blob;
    const int writesBefore = nvs_.state.counts.writes;

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::NewerVersion);
    EXPECT_EQ(nvs_.state.counts.writes, writesBefore);
    EXPECT_EQ(nvs_.state.blobs.values[recordKey()], blob);
}

// uses-cert: stamp GOLD DF33-9E6D-C308-D24B
TEST_F(PasswordStoreFixture, ALongerRecordOfALaterVersionIsNewer)
{
    nvs_.state.blobs.values[recordKey()] = std::vector<std::uint8_t>(
        ble_maint::kRecordMaxBytes + 1, ble_maint::kRecordVersion + 1);

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::NewerVersion);
}

// uses-cert: stamp GOLD C8AA-B552-F8C9-8415
TEST_F(PasswordStoreFixture, AReadFaultIsReportedApartFromCorruption)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::ReadFailed);
}

// uses-cert: stamp GOLD 5DB8-BCBA-832B-687A
TEST_F(PasswordStoreFixture, AFailedSaveLeavesTheOldRecord)
{
    const PasswordRecord old =
        recordFilledWith(ble_maint_test::kSrpVerifierFill);
    ASSERT_TRUE(store_.save(old).has_value());
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;

    const auto saved =
        store_.save(recordFilledWith(ble_maint_test::kSrpSaltFill));

    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), StoreError::WriteFailed);
    EXPECT_EQ(nvs_.state.blobs.values[recordKey()], old.serialize());
}

// uses-cert: stamp GOLD 419C-42B5-8993-052F
TEST_F(PasswordStoreFixture, AFailedCommitIsAWriteFailure)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;

    const auto saved =
        store_.save(recordFilledWith(ble_maint_test::kSrpVerifierFill));

    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), StoreError::WriteFailed);
}

// uses-cert: stamp GOLD F3EA-C1E0-9755-E473
TEST_F(PasswordStoreFixture, TheLargestRecordFitsTheStore)
{
    const std::array<std::uint8_t, ble_maint::kSrpSaltBytes> salt{};
    const std::vector<std::uint8_t> verifier(ble_maint::kSrpVerifierMaxBytes,
                                             1);
    const ble_maint::PasswordHash hash{{}, {},
                                       ble_maint::kDefaultPbkdf2Iterations};
    const auto record = PasswordRecord::make(salt, verifier, hash).value();

    ASSERT_TRUE(store_.save(record).has_value());
    const auto loaded = store_.load();

    ASSERT_TRUE(loaded.has_value() && loaded->has_value());
    EXPECT_EQ((*loaded)->serialize(), record.serialize());
}
