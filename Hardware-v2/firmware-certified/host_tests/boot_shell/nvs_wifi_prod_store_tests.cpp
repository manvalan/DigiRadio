// uses-cert: stamp-file GOLD CB6D-A1EA-8F93-609D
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
// uses-cert: stamp GOLD E808-F23C-C012-64C4
std::string recordKey()
{
    return std::string(boot_shell::kWifiProdNamespace) + "/" +
           boot_shell::kWifiProdRecordKey;
}

/// Valid credentials with the given network name.
// uses-cert: stamp GOLD A0A1-862B-5BEA-BF1D
boot::WifiCredentials credentialsOf(const char* ssid)
{
    return boot::WifiCredentials::create(ssid, kPassphrase).value();
}

}  // namespace

/// Fixture: the store over the fake NVS.
// uses-cert: stamp GOLD B066-DABA-C46F-6C3A
class WifiProdFixture : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kWifiProdNamespace};
    boot_shell::NvsWifiProdStore store_{blobs_};
};

/// With nothing stored, the read says the network name is missing, so the
/// next source is asked.
// uses-cert: stamp GOLD A179-47D2-4269-7A19
TEST_F(WifiProdFixture, NothingStoredReadsAsMissing)
{
    const auto read = store_.read();

    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::SsidMissing);
}

/// What is saved reads back, and sits in the production namespace.
// uses-cert: stamp GOLD 87B2-E275-1B92-BC64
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
// uses-cert: stamp GOLD F839-BF8B-604F-ECAB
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
// uses-cert: stamp GOLD 32FB-310F-DE10-2C49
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
// uses-cert: stamp GOLD EDE3-0651-FB35-3B4B
TEST_F(WifiProdFixture, TheSafeNamespaceIsNeverOpened)
{
    ASSERT_TRUE(store_.save(credentialsOf(kSsid)));
    static_cast<void>(store_.read());

    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kWifiProdNamespace);
    }
}

/// A corrupt record is an error and is left as it is.
// uses-cert: stamp GOLD 2C1C-F642-5449-C385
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
// uses-cert: stamp GOLD 7399-EF73-7052-D230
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
// uses-cert: stamp GOLD 1DAD-2DA2-2DC8-0207
TEST_F(WifiProdFixture, ReadFaultIsUnavailable)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto read = store_.read();

    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::StoreUnavailable);
}
