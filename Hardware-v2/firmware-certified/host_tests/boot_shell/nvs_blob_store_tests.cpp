// uses-cert: stamp-file GOLD 997D-67E1-F5F1-C602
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
// uses-cert: stamp GOLD 7A35-6CA3-204E-2B91
std::string stored(const char* nameSpace, const char* key)
{
    return std::string(nameSpace) + "/" + key;
}

}  // namespace

/// Fixture: a store over the fake NVS, in a namespace of the production.
// uses-cert: stamp GOLD 7409-44ED-4E9B-95BA
class NvsBlobStoreFixture : public ::testing::Test {
protected:
    /// Reads the blob into a buffer of the given size.
    // uses-cert: stamp GOLD 5B0D-4790-189C-6A9F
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

// uses-cert: stamp GOLD 2976-9BE5-0219-6EE0
TEST(NvsNamespaces, TheProductionNamespacesAreWritable)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("wifi_prod"));
    EXPECT_TRUE(boot_shell::isProductionNamespace("ble_maint"));
    EXPECT_TRUE(boot_shell::isProductionNamespace("boot_guard"));
}

// uses-cert: stamp GOLD A078-3E1D-90AA-AB16
TEST(NvsNamespaces, TheServicesNamespaceIsWritableAndIsNotTheSafeOne)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("dr_svc"));
    EXPECT_STREQ(boot_shell::kServicesNamespace, "dr_svc");
    EXPECT_STRNE(boot_shell::kServicesNamespace, boot::kSafeWifiNamespace);
}

/// The radio calibration has a writable namespace of its own.
// uses-cert: stamp GOLD 88AB-3860-9EF8-1F88
TEST(NvsNamespaces, TheRadioNamespaceIsWritableAndIsNotTheSafeOne)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("dr_radio"));
    EXPECT_STREQ(boot_shell::kRadioNamespace, "dr_radio");
    EXPECT_STRNE(boot_shell::kRadioNamespace, boot::kSafeWifiNamespace);
}

// uses-cert: stamp GOLD BD8E-3705-7143-7825
TEST(NvsNamespaces, TheSafeAndUnknownNamespacesAreNot)
{
    EXPECT_FALSE(boot_shell::isProductionNamespace(boot::kSafeWifiNamespace));
    EXPECT_FALSE(boot_shell::isProductionNamespace(""));
    EXPECT_FALSE(boot_shell::isProductionNamespace("ble_maint2"));
    EXPECT_FALSE(boot_shell::isProductionNamespace("ble_main"));
}

// uses-cert: stamp GOLD D281-44B3-06A0-6F71
TEST_F(NvsBlobStoreFixture, WriteStoresTheBlobAndCommits)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());

    EXPECT_EQ(nvs_.state.blobs.values[stored("ble_maint", kKey)], kBlob);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD 607F-5234-4F46-634F
TEST_F(NvsBlobStoreFixture, ReadReturnsWhatWasWritten)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());

    const auto size = readInto(kBlob.size());

    ASSERT_TRUE(size.has_value());
    ASSERT_TRUE(size->has_value());
    EXPECT_EQ(**size, kBlob.size());
    EXPECT_EQ(buffer_, kBlob);
}

// uses-cert: stamp GOLD CF5E-C849-F371-6A87
TEST_F(NvsBlobStoreFixture, MissingKeyReadsAsNothingNotAsAnError)
{
    const auto size = readInto(kBlob.size());

    ASSERT_TRUE(size.has_value());
    EXPECT_FALSE(size->has_value());
}

// uses-cert: stamp GOLD 845C-10D8-7714-405C
TEST_F(NvsBlobStoreFixture, BufferThatIsTooSmallIsReported)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());

    const auto size = readInto(kBlob.size() - 1);

    ASSERT_FALSE(size.has_value());
    EXPECT_EQ(size.error(), BlobError::TooLarge);
}

// uses-cert: stamp GOLD A577-05C6-DFD4-5C2D
TEST_F(NvsBlobStoreFixture, ReadFaultIsReported)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto size = readInto(kBlob.size());

    ASSERT_FALSE(size.has_value());
    EXPECT_EQ(size.error(), BlobError::ReadFailed);
}

// uses-cert: stamp GOLD 5CAF-11F9-F274-7C7F
TEST_F(NvsBlobStoreFixture, FailedOpenIsReportedAndNothingIsLeftOpen)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kBlob);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), BlobError::OpenFailed);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD AFA5-F87C-D71D-4EDA
TEST_F(NvsBlobStoreFixture, FailedSetIsReportedWithoutCommitAndClosesTheSession)
{
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kBlob);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), BlobError::WriteFailed);
    EXPECT_EQ(nvs_.state.blobs.commits, 0);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 94D6-499B-3AD1-7E50
TEST_F(NvsBlobStoreFixture, FailedCommitIsReportedAndClosesTheSession)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kBlob);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), BlobError::CommitFailed);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 4926-EE9F-B92C-D180
TEST_F(NvsBlobStoreFixture, EraseRemovesOnlyThatKey)
{
    ASSERT_TRUE(store_.write(kKey, kBlob).has_value());
    ASSERT_TRUE(store_.write(kOtherKey, kBlob).has_value());

    ASSERT_TRUE(store_.erase(kKey).has_value());

    EXPECT_EQ(nvs_.state.blobs.values.count(stored("ble_maint", kKey)), 0U);
    EXPECT_EQ(nvs_.state.blobs.values.count(stored("ble_maint", kOtherKey)),
              1U);
}

// uses-cert: stamp GOLD F4B5-6E64-92DA-C106
TEST_F(NvsBlobStoreFixture, ErasingAMissingKeyIsNotAnError)
{
    EXPECT_TRUE(store_.erase(kKey).has_value());
}

// uses-cert: stamp GOLD 252C-8C5B-1923-EFB4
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

// uses-cert: stamp GOLD E748-75C8-89F0-FD8B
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

// uses-cert: stamp GOLD 843A-3AEE-D8EE-6F8B
TEST_F(NvsBlobStoreFixture, ANamespaceThatDoesNotExistYetReadsAsNothing)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;

    const auto size = readInto(kBlob.size());

    ASSERT_TRUE(size.has_value());
    EXPECT_FALSE(size->has_value());
}
