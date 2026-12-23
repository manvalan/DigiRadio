// uses-cert: stamp-file GOLD 9650-0EB1-0B1D-8163
/// @file
/// Tests of the only writer of the safe Wi-Fi namespace.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "boot/partition_constants.hpp"
#include "boot_shell/nvs_safe_network_mirror.hpp"
#include "boot_shell/safe_wifi_credentials.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_esp_nvs_text_writer.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::MirrorError;
using boot_shell_test::kEspErrNvsFailed;

/// An open of the namespace for writing and one commit.
constexpr int kOpenAndCommit = 2;

/// The mirror over the fake NVS.
// uses-cert: stamp GOLD 7AEF-D64F-1BAD-6FF2
class NvsSafeNetworkMirrorFixture : public ::testing::Test {
protected:
    /// Stores the test network.
    // uses-cert: stamp GOLD 0755-6BD2-85D5-0C13
    std::expected<void, MirrorError> storeHome()
    {
        return mirror_.store(*boot::SafeCopyCredentials::make(
            boot_shell_test::kTestSsid, boot_shell_test::kTestPassphrase));
    }

    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell_test::FakeEspNvsTextWriter text_{nvs_};
    boot_shell::NvsSafeNetworkMirror mirror_{nvs_, text_};
};

}  // namespace

// uses-cert: stamp GOLD A065-D177-9CC4-186F
TEST_F(NvsSafeNetworkMirrorFixture, StoresNameThenPasswordThenCommitsOnce)
{
    ASSERT_TRUE(storeHome().has_value());

    const std::vector<std::string> expected{boot::kSafeWifiSsidKey,
                                            boot::kSafeWifiPassKey};
    EXPECT_EQ(text_.state.keys, expected);
    EXPECT_EQ(text_.state.commitsSeen, 0);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD 83A9-303E-E633-C396
TEST_F(NvsSafeNetworkMirrorFixture, TheSafeImageReadsWhatWasStored)
{
    ASSERT_TRUE(storeHome().has_value());

    const boot_shell::SafeWifiCredentials safe(nvs_);
    const auto read = safe.read();

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->ssid(), boot_shell_test::kTestSsid);
    EXPECT_EQ(read->password().reveal(), boot_shell_test::kTestPassphrase);
}

// uses-cert: stamp GOLD E491-7A5B-9B4F-3C4E
TEST_F(NvsSafeNetworkMirrorFixture, AnOpenNetworkStoresAnEmptyPassword)
{
    const auto open = boot::SafeCopyCredentials::make("net", "");

    ASSERT_TRUE(mirror_.store(*open).has_value());

    const std::string key = std::string(boot::kSafeWifiNamespace) + "/" +
                            boot::kSafeWifiPassKey;
    ASSERT_EQ(nvs_.state.texts.count(key), 1U);
    EXPECT_TRUE(nvs_.state.texts[key].empty());
}

/// Nothing but the open and the commit touches the storage: no erase.
// uses-cert: stamp GOLD 1ED1-0CD4-D101-95F8
TEST_F(NvsSafeNetworkMirrorFixture, OpensOnlyTheSafeNamespaceAndErasesNothing)
{
    ASSERT_TRUE(storeHome().has_value());

    const std::vector<std::string> expected{boot::kSafeWifiNamespace};
    EXPECT_EQ(nvs_.state.openedNamespaces, expected);
    EXPECT_EQ(nvs_.state.counts.writes, kOpenAndCommit);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD E6C8-8244-96F8-316B
TEST_F(NvsSafeNetworkMirrorFixture, AFailedOpenWritesNothing)
{
    nvs_.state.faults.open = kEspErrNvsFailed;

    const auto stored = storeHome();

    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), MirrorError::OpenFailed);
    EXPECT_TRUE(text_.state.keys.empty());
}

// uses-cert: stamp GOLD 69B5-AE04-9A02-E8A5
TEST_F(NvsSafeNetworkMirrorFixture, AFailedNameLeavesThePasswordUnwritten)
{
    text_.state.failingKey = boot::kSafeWifiSsidKey;

    const auto stored = storeHome();

    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), MirrorError::WriteFailed);
    EXPECT_EQ(text_.state.keys.size(), 1U);
    EXPECT_EQ(nvs_.state.blobs.commits, 0);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 8E5F-18DF-8872-C754
TEST_F(NvsSafeNetworkMirrorFixture, AFailedPasswordIsNotCommitted)
{
    text_.state.failingKey = boot::kSafeWifiPassKey;

    const auto stored = storeHome();

    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), MirrorError::WriteFailed);
    EXPECT_EQ(nvs_.state.blobs.commits, 0);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 04EF-B29E-5AF7-F394
TEST_F(NvsSafeNetworkMirrorFixture, AFailedCommitIsReported)
{
    nvs_.state.faults.commit = kEspErrNvsFailed;

    const auto stored = storeHome();

    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), MirrorError::CommitFailed);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}
