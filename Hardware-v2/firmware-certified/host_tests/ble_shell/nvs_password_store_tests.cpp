// uses-cert: stamp-file GOLD 278E-D87E-EB13-1875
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
// uses-cert: stamp GOLD 9EA9-4D0E-F0D8-183E
std::string recordKey()
{
    return std::string(boot_shell::kBleMaintNamespace) + "/" +
           ble_shell::kPasswordRecordKey;
}

/// A valid record with the given fill byte in its verifier.
// uses-cert: stamp GOLD 5063-B9A5-2D5C-AAF3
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
// uses-cert: stamp GOLD 25A4-B32F-753A-2AEA
class PasswordStoreFixture : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kBleMaintNamespace};
    ble_shell::NvsPasswordStore store_{blobs_};
};

// uses-cert: stamp GOLD BEDC-3E46-B9C2-8A8A
TEST_F(PasswordStoreFixture, NothingStoredLoadsAsNothing)
{
    const auto loaded = store_.load();

    ASSERT_TRUE(loaded.has_value());
    EXPECT_FALSE(loaded->has_value());
}

// uses-cert: stamp GOLD 09E1-ADD7-CFF2-28D4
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

// uses-cert: stamp GOLD 57DF-7EB9-3A50-2D96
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

// uses-cert: stamp GOLD 5009-A195-AF78-F93D
TEST_F(PasswordStoreFixture, ABlobLargerThanAnyRecordIsCorrupt)
{
    nvs_.state.blobs.values[recordKey()] =
        std::vector<std::uint8_t>(ble_maint::kRecordMaxBytes + 1, 1);

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::Corrupt);
}

// uses-cert: stamp GOLD 9D64-E94A-3C47-96EE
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

// uses-cert: stamp GOLD 48A4-8D3C-6CE9-F7D0
TEST_F(PasswordStoreFixture, ALongerRecordOfALaterVersionIsNewer)
{
    nvs_.state.blobs.values[recordKey()] = std::vector<std::uint8_t>(
        ble_maint::kRecordMaxBytes + 1, ble_maint::kRecordVersion + 1);

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::NewerVersion);
}

// uses-cert: stamp GOLD EE4A-1146-4F23-0683
TEST_F(PasswordStoreFixture, AReadFaultIsReportedApartFromCorruption)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto loaded = store_.load();

    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), StoreError::ReadFailed);
}

// uses-cert: stamp GOLD CCFF-C567-FF1C-C6A9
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

// uses-cert: stamp GOLD 02D6-A98F-BE5A-DD66
TEST_F(PasswordStoreFixture, AFailedCommitIsAWriteFailure)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;

    const auto saved =
        store_.save(recordFilledWith(ble_maint_test::kSrpVerifierFill));

    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), StoreError::WriteFailed);
}

// uses-cert: stamp GOLD 491B-FFC3-922C-5E53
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
