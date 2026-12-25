// uses-cert: stamp-file GOLD BFBA-C3AE-3049-E50C
/// @file
/// Tests of SafeWifiCredentials: read-only access to the safe Wi-Fi keys.
#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>

#include "boot/partition_constants.hpp"
#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/safe_wifi_credentials.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::CredError;
using boot_shell_test::FakeEspNvsApi;

/// Name the fake stores a value under: the safe namespace and the key.
// uses-cert: stamp GOLD 5980-E983-051F-ADA9
std::string safeKey(const char* key)
{
    return std::string(boot::kSafeWifiNamespace) + "/" + key;
}

/// Text of the given length made of one repeated character.
// uses-cert: stamp GOLD C40F-95F1-936F-956B
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'x');
}

/// Fixture: an NVS fake with the safe Wi-Fi keys stored as the tests need.
// uses-cert: stamp GOLD CFF8-AAA7-6649-13BC
class SafeWifiFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 2D87-6C33-2932-3272
    void storeSsid(std::string value)
    {
        nvs_.state.texts[safeKey(boot::kSafeWifiSsidKey)] = std::move(value);
    }

    // uses-cert: stamp GOLD 00A4-54EE-CDB0-FB55
    void storePassphrase(std::string value)
    {
        nvs_.state.texts[safeKey(boot::kSafeWifiPassKey)] = std::move(value);
    }

    // uses-cert: stamp GOLD 63B9-4890-4A44-E292
    void storeValidPair()
    {
        storeSsid(boot_shell_test::kTestSsid);
        storePassphrase(boot_shell_test::kTestPassphrase);
    }

    FakeEspNvsApi nvs_;
    boot_shell::SafeWifiCredentials source_{nvs_};
};

}  // namespace

// uses-cert: stamp GOLD E194-6636-424F-CCC3
TEST_F(SafeWifiFixture, ValidValuesBecomeCredentials)
{
    storeValidPair();

    const auto credentials = source_.read();

    ASSERT_TRUE(credentials.has_value());
    EXPECT_EQ(credentials->ssid(), boot_shell_test::kTestSsid);
    EXPECT_EQ(credentials->password().reveal(),
              boot_shell_test::kTestPassphrase);
}

/// A stored hex key of 64 digits is read whole.
// uses-cert: stamp GOLD 8505-9960-698A-810C
TEST_F(SafeWifiFixture, AStoredHexKeyIsReadWhole)
{
    const std::string key(boot::kWifiPskHexDigits, 'a');
    storeSsid(boot_shell_test::kTestSsid);
    storePassphrase(key);

    const auto credentials = source_.read();

    ASSERT_TRUE(credentials.has_value());
    EXPECT_EQ(credentials->password().reveal(), key);
}

// uses-cert: stamp GOLD 65E5-55BF-AF22-F46C
TEST_F(SafeWifiFixture, EmptyPassphraseIsAnOpenNetwork)
{
    storeSsid("open-net");
    storePassphrase("");

    const auto credentials = source_.read();

    ASSERT_TRUE(credentials.has_value());
    EXPECT_TRUE(credentials->password().reveal().empty());
}

// uses-cert: stamp GOLD 1E24-1BE6-C9CB-B838
TEST_F(SafeWifiFixture, MissingSsidIsRefused)
{
    storePassphrase(boot_shell_test::kTestPassphrase);

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::SsidMissing);
}

// uses-cert: stamp GOLD 3B9B-B4A0-8FC5-5754
TEST_F(SafeWifiFixture, MissingPassphraseIsRefused)
{
    storeSsid(boot_shell_test::kTestSsid);

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::PassphraseMissing);
}

// uses-cert: stamp GOLD C835-A108-774D-C27F
TEST_F(SafeWifiFixture, OverlongSsidIsRefused)
{
    storeSsid(textOfLength(boot::kWifiSsidMaxBytes + 1));
    storePassphrase(boot_shell_test::kTestPassphrase);

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::SsidTooLong);
}

// uses-cert: stamp GOLD EF5E-CAFE-BE08-2933
TEST_F(SafeWifiFixture, OverlongPassphraseIsRefused)
{
    storeSsid(boot_shell_test::kTestSsid);
    storePassphrase(textOfLength(boot::kWifiPskHexDigits + 1));

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::PassphraseTooLong);
}

// uses-cert: stamp GOLD E369-81CF-0464-5E3D
TEST_F(SafeWifiFixture, ShortPassphraseIsRefused)
{
    storeSsid(boot_shell_test::kTestSsid);
    storePassphrase(textOfLength(boot::kWifiPassphraseMinBytes - 1));

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::PassphraseTooShort);
}

// uses-cert: stamp GOLD 6F7E-9356-A3A5-1BA7
TEST_F(SafeWifiFixture, UnopenableNamespaceIsUnavailable)
{
    storeValidPair();
    nvs_.state.faults.open = boot_shell_test::kEspErrFlashFailed;

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::StoreUnavailable);
}

// uses-cert: stamp GOLD D1BC-0208-F3E4-A361
TEST_F(SafeWifiFixture, UnreadableValueIsUnavailable)
{
    storeValidPair();
    nvs_.state.faults.get = boot_shell_test::kEspErrFlashFailed;

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::StoreUnavailable);
}

// uses-cert: stamp GOLD 6E8C-D111-FD4B-DB65
TEST_F(SafeWifiFixture, ReadOpensOnlyTheSafeNamespaceReadOnlyAndWritesNothing)
{
    storeValidPair();

    static_cast<void>(source_.read());

    ASSERT_EQ(nvs_.state.openedNamespaces.size(), 1U);
    EXPECT_EQ(nvs_.state.openedNamespaces.front(),
              std::string(boot::kSafeWifiNamespace));
    EXPECT_EQ(nvs_.state.counts.writes, 0);
    EXPECT_EQ(nvs_.state.counts.closes, 1);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD A66E-4F0B-1943-938D
TEST_F(SafeWifiFixture, SessionIsClosedWhenTheValueIsRefused)
{
    storeSsid(textOfLength(boot::kWifiSsidMaxBytes + 1));

    static_cast<void>(source_.read());

    EXPECT_EQ(nvs_.state.counts.closes, 1);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

/// A board whose safe namespace was never written saved no network there: it
/// is not a store that cannot be read.
// uses-cert: stamp GOLD 5B0C-0C39-E103-5EBC
TEST_F(SafeWifiFixture, AMissingNamespaceHasNoNetwork)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::SsidMissing);
}
