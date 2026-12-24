// uses-cert: stamp-file GOLD 1C4A-A3A6-B3CD-4D02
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
// uses-cert: stamp GOLD 9B66-3673-251E-F6DB
class NvsSafeNetworkMirrorFixture : public ::testing::Test {
protected:
    /// Stores the test network.
    // uses-cert: stamp GOLD 381E-9D44-57DC-E6EB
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

// uses-cert: stamp GOLD 4766-DC29-FB47-8018
TEST_F(NvsSafeNetworkMirrorFixture, StoresNameThenPasswordThenCommitsOnce)
{
    ASSERT_TRUE(storeHome().has_value());

    const std::vector<std::string> expected{boot::kSafeWifiSsidKey,
                                            boot::kSafeWifiPassKey};
    EXPECT_EQ(text_.state.keys, expected);
    EXPECT_EQ(text_.state.commitsSeen, 0);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD FB13-424B-B15C-F624
TEST_F(NvsSafeNetworkMirrorFixture, TheSafeImageReadsWhatWasStored)
{
    ASSERT_TRUE(storeHome().has_value());

    const boot_shell::SafeWifiCredentials safe(nvs_);
    const auto read = safe.read();

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->ssid(), boot_shell_test::kTestSsid);
    EXPECT_EQ(read->password().reveal(), boot_shell_test::kTestPassphrase);
}

// uses-cert: stamp GOLD 8F60-ECDD-BF4A-2BD0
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
// uses-cert: stamp GOLD 44C5-40C9-4995-DC3E
TEST_F(NvsSafeNetworkMirrorFixture, OpensOnlyTheSafeNamespaceAndErasesNothing)
{
    ASSERT_TRUE(storeHome().has_value());

    const std::vector<std::string> expected{boot::kSafeWifiNamespace};
    EXPECT_EQ(nvs_.state.openedNamespaces, expected);
    EXPECT_EQ(nvs_.state.counts.writes, kOpenAndCommit);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD D3BD-015D-13C1-03F9
TEST_F(NvsSafeNetworkMirrorFixture, AFailedOpenWritesNothing)
{
    nvs_.state.faults.open = kEspErrNvsFailed;

    const auto stored = storeHome();

    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), MirrorError::OpenFailed);
    EXPECT_TRUE(text_.state.keys.empty());
}

// uses-cert: stamp GOLD D37C-2C13-8250-7671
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

// uses-cert: stamp GOLD B8F9-F9EE-9008-8D54
TEST_F(NvsSafeNetworkMirrorFixture, AFailedPasswordIsNotCommitted)
{
    text_.state.failingKey = boot::kSafeWifiPassKey;

    const auto stored = storeHome();

    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), MirrorError::WriteFailed);
    EXPECT_EQ(nvs_.state.blobs.commits, 0);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 9CD2-EE1F-09E7-84EB
TEST_F(NvsSafeNetworkMirrorFixture, AFailedCommitIsReported)
{
    nvs_.state.faults.commit = kEspErrNvsFailed;

    const auto stored = storeHome();

    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), MirrorError::CommitFailed);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}
