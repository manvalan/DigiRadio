// uses-cert: stamp-file GOLD E98D-A7AC-5746-6EE7
/// @file
/// Tests of NvsBlobStore and of the list of namespaces the production may
/// write: the safe Wi-Fi namespace is readable, never writable.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "boot/partition_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot_shell::BlobError;
using boot_shell_test::FakeEspNvsApi;

/// Key and namespace of the blobs of the tests.
constexpr char kKey[] = "rec";
constexpr char kOtherKey[] = "other";
constexpr std::size_t kBlobBytes = boot_shell_test::kTestBlobBytes;

/// Bytes of the test blob, and a buffer that holds it with room to spare.
const std::vector<std::uint8_t> kBlob(kBlobBytes, 1);

/// Name the fake stores a blob under.
// uses-cert: stamp GOLD 7399-3A97-BB57-15E0
std::string stored(const char* nameSpace, const char* key)
{
    return std::string(nameSpace) + "/" + key;
}

}  // namespace

/// Fixture: a store over the fake NVS, in a namespace of the production.
// uses-cert: stamp GOLD 9F8D-BB97-0F6F-8BC4
class NvsBlobStoreFixture : public ::testing::Test {
protected:
    /// Reads the blob into a buffer of the given size.
    // uses-cert: stamp GOLD E064-6A17-D747-107D
    std::expected<std::optional<std::size_t>, BlobError> readInto(
        std::size_t capacity)
    {
        buffer_.assign(capacity, 0);
        return store_.read(kKey, buffer_);
    }

    FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore store_{nvs_, boot_shell::kBleMaintNamespace};
    std::vector<std::uint8_t> buffer_;
};

// uses-cert: stamp GOLD 230C-6696-BD35-699D
TEST(NvsNamespaces, TheProductionNamespacesAreWritable)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("wifi_prod"));
    EXPECT_TRUE(boot_shell::isProductionNamespace("ble_maint"));
    EXPECT_TRUE(boot_shell::isProductionNamespace("boot_guard"));
}

// uses-cert: stamp GOLD 7F44-FDD4-CA2E-5FA2
TEST(NvsNamespaces, TheServicesNamespaceIsWritableAndIsNotTheSafeOne)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("dr_svc"));
    EXPECT_STREQ(boot_shell::kServicesNamespace, "dr_svc");
    EXPECT_STRNE(boot_shell::kServicesNamespace, boot::kSafeWifiNamespace);
}

/// The radio calibration has a writable namespace of its own.
// uses-cert: stamp GOLD AB93-BD13-96DD-15D1
TEST(NvsNamespaces, TheRadioNamespaceIsWritableAndIsNotTheSafeOne)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("dr_radio"));
    EXPECT_STREQ(boot_shell::kRadioNamespace, "dr_radio");
    EXPECT_STRNE(boot_shell::kRadioNamespace, boot::kSafeWifiNamespace);
}

// uses-cert: stamp GOLD 850F-D49E-BF6A-4992
TEST(NvsNamespaces, TheSafeAndUnknownNamespacesAreNot)
{
    EXPECT_FALSE(boot_shell::isProductionNamespace(boot::kSafeWifiNamespace));
    EXPECT_FALSE(boot_shell::isProductionNamespace(""));
    EXPECT_FALSE(boot_shell::isProductionNamespace("ble_maint2"));
    EXPECT_FALSE(boot_shell::isProductionNamespace("ble_main"));
}

// uses-cert: stamp GOLD 4744-083A-09BC-4735
TEST_F(NvsBlobStoreFixture, WriteStoresTheBlobAndCommits)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());

    EXPECT_EQ(nvs_.state.blobs.values[stored("ble_maint", kKey)], kBlob);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD 6D12-4149-5A82-8B3A
TEST_F(NvsBlobStoreFixture, ReadReturnsWhatWasWritten)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());

    const auto size = readInto(kBlob.size());

    ASSERT_TRUE(size.has_value());
    ASSERT_TRUE(size->has_value());
    EXPECT_EQ(**size, kBlob.size());
    EXPECT_EQ(buffer_, kBlob);
}

// uses-cert: stamp GOLD E58B-8668-6CDC-7662
TEST_F(NvsBlobStoreFixture, MissingKeyReadsAsNothingNotAsAnError)
{
    const auto size = readInto(kBlob.size());

    ASSERT_TRUE(size.has_value());
    EXPECT_FALSE(size->has_value());
}

// uses-cert: stamp GOLD A6D3-30A5-317E-357E
TEST_F(NvsBlobStoreFixture, BufferThatIsTooSmallIsReported)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());

    const auto size = readInto(kBlob.size() - 1);

    ASSERT_FALSE(size.has_value());
    EXPECT_EQ(size.error(), BlobError::TooLarge);
}

// uses-cert: stamp GOLD 4F6A-9F8A-50EA-FC18
TEST_F(NvsBlobStoreFixture, ReadFaultIsReported)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto size = readInto(kBlob.size());

    ASSERT_FALSE(size.has_value());
    EXPECT_EQ(size.error(), BlobError::ReadFailed);
}

// uses-cert: stamp GOLD 1CE9-7C6E-9EB2-5BD4
TEST_F(NvsBlobStoreFixture, FailedOpenIsReportedAndNothingIsLeftOpen)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kBlob);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), BlobError::OpenFailed);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 5D33-DB1E-424E-E0AE
TEST_F(NvsBlobStoreFixture, FailedSetIsReportedWithoutCommitAndClosesTheSession)
{
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kBlob);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), BlobError::WriteFailed);
    EXPECT_EQ(nvs_.state.blobs.commits, 0);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 96D0-A80B-738B-E3B0
TEST_F(NvsBlobStoreFixture, FailedCommitIsReportedAndClosesTheSession)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kBlob);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), BlobError::CommitFailed);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD E6A8-3BF2-88B4-47D0
TEST_F(NvsBlobStoreFixture, EraseRemovesOnlyThatKey)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());
    ASSERT_TRUE(store_.write(kOtherKey, kBlob).has_value());

    ASSERT_TRUE(store_.erase(kKey).has_value());

    EXPECT_EQ(nvs_.state.blobs.values.count(stored("ble_maint", kKey)), 0U);
    EXPECT_EQ(nvs_.state.blobs.values.count(stored("ble_maint", kOtherKey)),
              1U);
}

// uses-cert: stamp GOLD F681-A928-72AE-3518
TEST_F(NvsBlobStoreFixture, ErasingAMissingKeyIsNotAnError)
{
    EXPECT_TRUE(store_.erase(kKey).has_value());
}

// uses-cert: stamp GOLD 2088-EF8C-CA5B-0EC2
TEST(NvsBlobStore, TheSafeNamespaceIsNeverWrittenNorErased)
{
    FakeEspNvsApi nvs;
    boot_shell::NvsBlobStore safe(nvs, boot::kSafeWifiNamespace);

    const auto written = safe.write(kKey, kBlob);
    const auto erased = safe.erase(kKey);

    ASSERT_FALSE(written.has_value());
    ASSERT_FALSE(erased.has_value());
    EXPECT_EQ(written.error(), BlobError::NamespaceNotWritable);
    EXPECT_EQ(erased.error(), BlobError::NamespaceNotWritable);
    EXPECT_EQ(nvs.state.counts.writes, 0);
    EXPECT_TRUE(nvs.state.openedNamespaces.empty());
}

// uses-cert: stamp GOLD 91C4-74C6-274E-9B4D
TEST(NvsBlobStore, TheSafeNamespaceCanBeRead)
{
    FakeEspNvsApi nvs;
    nvs.state.blobs.values[stored(boot::kSafeWifiNamespace, kKey)] = kBlob;
    boot_shell::NvsBlobStore safe(nvs, boot::kSafeWifiNamespace);
    std::array<std::uint8_t, boot_shell_test::kTestBufferBytes> buffer{};

    const auto size = safe.read(kKey, buffer);

    ASSERT_TRUE(size.has_value());
    ASSERT_TRUE(size->has_value());
    EXPECT_EQ(**size, kBlob.size());
}

// uses-cert: stamp GOLD 6686-22BF-A39F-6121
TEST_F(NvsBlobStoreFixture, ANamespaceThatDoesNotExistYetReadsAsNothing)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;

    const auto size = readInto(kBlob.size());

    ASSERT_TRUE(size.has_value());
    EXPECT_FALSE(size->has_value());
}
