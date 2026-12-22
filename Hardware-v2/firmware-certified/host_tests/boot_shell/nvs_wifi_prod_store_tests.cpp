// uses-cert: stamp-file GOLD 67CD-5293-CE87-C589
/// @file
/// Host tests of the production Wi-Fi credentials store over the fake NVS:
/// they live in the production namespace only, a corrupt record is an error
/// that is never rewritten, a failed write leaves the old credentials.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/wifi_constants.hpp"
#include "boot/wifi_credential_record.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/nvs_wifi_prod_store.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

/// Plainly fake credentials, and a second pair.
constexpr char kSsid[] = "test-ssid";
constexpr char kPassphrase[] = "fake-pass-for-tests";
constexpr char kOtherSsid[] = "other-ssid";
/// Ten bytes, one of them outside ASCII (0xE8).
constexpr char kEightBitPassphrase[] =
    "pass\xE8"
    "word!";

/// Name the fake stores the record under.
// uses-cert: stamp GOLD C858-705C-C0A9-DB4A
std::string recordKey()
{
    return std::string(boot_shell::kWifiProdNamespace) + "/" +
           boot_shell::kWifiProdRecordKey;
}

/// Valid credentials with the given network name.
// uses-cert: stamp GOLD 4E32-8359-2267-A3CB
boot::WifiCredentials credentialsOf(const char* ssid)
{
    return boot::WifiCredentials::create(ssid, kPassphrase).value();
}

}  // namespace

/// Fixture: the store over the fake NVS.
// uses-cert: stamp GOLD 5D6F-C87B-745C-61CC
class WifiProdFixture : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kWifiProdNamespace};
    boot_shell::NvsWifiProdStore store_{blobs_};
};

/// With nothing stored, the read says the network name is missing, so the
/// next source is asked.
// uses-cert: stamp GOLD 2D1F-A1C3-6967-8DEF
TEST_F(WifiProdFixture, NothingStoredReadsAsMissing)
{
    const auto read = store_.read();

    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::SsidMissing);
}

/// What is saved reads back, and sits in the production namespace.
// uses-cert: stamp GOLD 01B0-D474-A515-185B
TEST_F(WifiProdFixture, SavedCredentialsReadBack)
{
    ASSERT_TRUE(store_.save(credentialsOf(kSsid)));

    const auto read = store_.read();

    ASSERT_TRUE(read);
    EXPECT_EQ(read->ssid(), kSsid);
    EXPECT_EQ(read->password().reveal(), kPassphrase);
    EXPECT_EQ(nvs_.state.blobs.values.count(recordKey()), 1U);
}

/// A passphrase may hold any byte: it is accepted, saved and read back whole.
// uses-cert: stamp GOLD 178A-6018-43F3-AC1B
TEST_F(WifiProdFixture, APassphraseWithAByteOutsideAsciiReadsBackWhole)
{
    const auto made =
        boot::WifiCredentials::create(kSsid, kEightBitPassphrase);
    ASSERT_TRUE(made);
    ASSERT_TRUE(store_.save(*made));

    const auto read = store_.read();

    ASSERT_TRUE(read);
    EXPECT_EQ(read->password().reveal(), kEightBitPassphrase);
}

/// The longest record, a full SSID with a hex key, is saved and read back.
// uses-cert: stamp GOLD A7CA-6E4F-A044-B202
TEST_F(WifiProdFixture, TheLongestRecordReadsBack)
{
    const std::string ssid(boot::kWifiSsidMaxBytes, 's');
    const std::string key(boot::kWifiPskHexDigits, 'a');
    const auto made = boot::WifiCredentials::create(ssid, key);
    ASSERT_TRUE(made);
    ASSERT_TRUE(store_.save(*made));

    const auto read = store_.read();

    ASSERT_TRUE(read);
    EXPECT_EQ(read->ssid(), ssid);
    EXPECT_EQ(read->password().reveal(), key);
}

/// Only the production namespace is ever opened: the safe one is not.
// uses-cert: stamp GOLD 0E38-3F6C-F14C-CD7F
TEST_F(WifiProdFixture, TheSafeNamespaceIsNeverOpened)
{
    ASSERT_TRUE(store_.save(credentialsOf(kSsid)));
    static_cast<void>(store_.read());

    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kWifiProdNamespace);
    }
}

/// A corrupt record is an error and is left as it is.
// uses-cert: stamp GOLD 6F14-CAC5-E98E-8EAC
TEST_F(WifiProdFixture, CorruptRecordIsAnErrorAndNeverTouched)
{
    const std::vector<std::uint8_t> junk(2, 1);
    nvs_.state.blobs.values[recordKey()] = junk;
    const int writesBefore = nvs_.state.counts.writes;

    const auto read = store_.read();

    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::StoreUnavailable);
    EXPECT_EQ(nvs_.state.counts.writes, writesBefore);
    EXPECT_EQ(nvs_.state.blobs.values[recordKey()], junk);
}

/// A failed write keeps the old credentials and says so.
// uses-cert: stamp GOLD D954-2BE3-3AE3-5F76
TEST_F(WifiProdFixture, FailedSaveKeepsTheOldCredentials)
{
    ASSERT_TRUE(store_.save(credentialsOf(kSsid)));
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;

    const auto saved = store_.save(credentialsOf(kOtherSsid));

    ASSERT_FALSE(saved);
    EXPECT_EQ(saved.error(), boot::CredError::StoreUnavailable);
    EXPECT_EQ(store_.read()->ssid(), kSsid);
}

/// A read fault is reported as unavailable, not as missing.
// uses-cert: stamp GOLD E0E6-FB60-E88D-2BCF
TEST_F(WifiProdFixture, ReadFaultIsUnavailable)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto read = store_.read();

    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::StoreUnavailable);
}
