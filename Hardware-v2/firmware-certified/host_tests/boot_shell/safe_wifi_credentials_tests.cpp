// uses-cert: stamp-file GOLD 2BE1-B772-1B76-D04D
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
// uses-cert: stamp GOLD 6540-01F7-9A0A-DE95
std::string safeKey(const char* key)
{
    return std::string(boot::kSafeWifiNamespace) + "/" + key;
}

/// Text of the given length made of one repeated character.
// uses-cert: stamp GOLD ABFB-C092-2B56-5D08
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'x');
}

/// Fixture: an NVS fake with the safe Wi-Fi keys stored as the tests need.
// uses-cert: stamp GOLD 5895-BA47-BB85-4DDC
class SafeWifiFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 7F5D-B89B-CFD4-AF92
    void storeSsid(std::string value)
    {
        nvs_.state.texts[safeKey(boot::kSafeWifiSsidKey)] = std::move(value);
    }

    // uses-cert: stamp GOLD 9AF3-E5E9-ECF1-24CC
    void storePassphrase(std::string value)
    {
        nvs_.state.texts[safeKey(boot::kSafeWifiPassKey)] = std::move(value);
    }

    // uses-cert: stamp GOLD 1E62-1F3E-EF5F-196F
    void storeValidPair()
    {
        storeSsid(boot_shell_test::kTestSsid);
        storePassphrase(boot_shell_test::kTestPassphrase);
    }

    FakeEspNvsApi nvs_;
    boot_shell::SafeWifiCredentials source_{nvs_};
};

}  // namespace

// uses-cert: stamp GOLD 4C4D-91FE-06A3-284C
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
// uses-cert: stamp GOLD 2965-1148-A03E-DDF0
TEST_F(SafeWifiFixture, AStoredHexKeyIsReadWhole)
{
    const std::string key(boot::kWifiPskHexDigits, 'a');
    storeSsid(boot_shell_test::kTestSsid);
    storePassphrase(key);

    const auto credentials = source_.read();

    ASSERT_TRUE(credentials.has_value());
    EXPECT_EQ(credentials->password().reveal(), key);
}

// uses-cert: stamp GOLD 65E9-9F76-DF52-07BC
TEST_F(SafeWifiFixture, EmptyPassphraseIsAnOpenNetwork)
{
    storeSsid("open-net");
    storePassphrase("");

    const auto credentials = source_.read();

    ASSERT_TRUE(credentials.has_value());
    EXPECT_TRUE(credentials->password().reveal().empty());
}

// uses-cert: stamp GOLD F190-F76F-12E8-19AC
TEST_F(SafeWifiFixture, MissingSsidIsRefused)
{
    storePassphrase(boot_shell_test::kTestPassphrase);

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::SsidMissing);
}

// uses-cert: stamp GOLD B072-39EF-D9D4-40B9
TEST_F(SafeWifiFixture, MissingPassphraseIsRefused)
{
    storeSsid(boot_shell_test::kTestSsid);

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::PassphraseMissing);
}

// uses-cert: stamp GOLD 263B-3545-02F5-9256
TEST_F(SafeWifiFixture, OverlongSsidIsRefused)
{
    storeSsid(textOfLength(boot::kWifiSsidMaxBytes + 1));
    storePassphrase(boot_shell_test::kTestPassphrase);

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::SsidTooLong);
}

// uses-cert: stamp GOLD 3799-C87C-D501-9415
TEST_F(SafeWifiFixture, OverlongPassphraseIsRefused)
{
    storeSsid(boot_shell_test::kTestSsid);
    storePassphrase(textOfLength(boot::kWifiPskHexDigits + 1));

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::PassphraseTooLong);
}

// uses-cert: stamp GOLD A704-0FDF-5A01-780E
TEST_F(SafeWifiFixture, ShortPassphraseIsRefused)
{
    storeSsid(boot_shell_test::kTestSsid);
    storePassphrase(textOfLength(boot::kWifiPassphraseMinBytes - 1));

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::PassphraseTooShort);
}

// uses-cert: stamp GOLD 9A62-B494-B418-90D2
TEST_F(SafeWifiFixture, UnopenableNamespaceIsUnavailable)
{
    storeValidPair();
    nvs_.state.faults.open = boot_shell_test::kEspErrFlashFailed;

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::StoreUnavailable);
}

// uses-cert: stamp GOLD B1D7-743A-3CC7-ED26
TEST_F(SafeWifiFixture, UnreadableValueIsUnavailable)
{
    storeValidPair();
    nvs_.state.faults.get = boot_shell_test::kEspErrFlashFailed;

    const auto credentials = source_.read();

    ASSERT_FALSE(credentials.has_value());
    EXPECT_EQ(credentials.error(), CredError::StoreUnavailable);
}

// uses-cert: stamp GOLD 5A84-E73E-339E-B849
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

// uses-cert: stamp GOLD BB07-64A1-A61B-9ED0
TEST_F(SafeWifiFixture, SessionIsClosedWhenTheValueIsRefused)
{
    storeSsid(textOfLength(boot::kWifiSsidMaxBytes + 1));

    static_cast<void>(source_.read());

    EXPECT_EQ(nvs_.state.counts.closes, 1);
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}
