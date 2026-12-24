// uses-cert: stamp-file GOLD 77CC-E584-C3AF-F84E
/// @file
/// Host tests of the validated Wi-Fi credentials and of their secret password.

#include <cstddef>
#include <concepts>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"

namespace {

/// Network name used by the tests that do not check its length.
constexpr char kHomeSsid[] = "test-network-ssid";

/// Passphrase used by the tests that do not check its length.
constexpr char kHomePassphrase[] = "fake-passphrase-for-tests";

/// A pre-shared key of 64 hex digits, in both cases.
constexpr char kHexKey[] =
    "0123456789abcdef0123456789ABCDEF0123456789abcdef0123456789ABCDEF";

/// Text of the given length, made of one repeated character.
// uses-cert: stamp GOLD 661C-C6D5-61F2-B4A6
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'x');
}

/// True when a value of type T can be written to a stream.
template <typename T>
// uses-cert: stamp GOLD 8617-40D3-D98A-BB9D
concept Printable = requires(std::ostringstream& out, const T& value) {
    out << value;
};

}  // namespace

/// A network name of one byte and one of the maximum length are accepted.
// uses-cert: stamp GOLD 7E7C-B392-6331-5210
TEST(WifiCredentials, AcceptsSsidOfOneAndMaximumBytes)
{
    EXPECT_TRUE(boot::WifiCredentials::create(textOfLength(1), "").has_value());
    EXPECT_TRUE(boot::WifiCredentials::create(
                    textOfLength(boot::kWifiSsidMaxBytes), "")
                    .has_value());
}

/// A network name with no bytes is refused.
// uses-cert: stamp GOLD 4660-A570-0576-BDB4
TEST(WifiCredentials, RejectsEmptySsid)
{
    const auto made = boot::WifiCredentials::create("", kHomePassphrase);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::SsidEmpty);
}

/// A network name longer than the maximum is refused.
// uses-cert: stamp GOLD 6DEC-F1F5-3E7B-0DF4
TEST(WifiCredentials, RejectsSsidLongerThanTheMaximum)
{
    const auto made = boot::WifiCredentials::create(
        textOfLength(boot::kWifiSsidMaxBytes + 1), kHomePassphrase);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::SsidTooLong);
}

/// An open network has an empty password, which is accepted.
// uses-cert: stamp GOLD C1EC-E1AB-41C9-9A44
TEST(WifiCredentials, AcceptsEmptyPasswordForOpenNetwork)
{
    const auto made = boot::WifiCredentials::create(kHomeSsid, "");
    ASSERT_TRUE(made.has_value());
    EXPECT_TRUE(made->password().reveal().empty());
}

/// Passphrases of the minimum and of the maximum length are accepted.
// uses-cert: stamp GOLD FFF5-19C7-9B3E-F49C
TEST(WifiCredentials, AcceptsPassphraseOfMinimumAndMaximumBytes)
{
    EXPECT_TRUE(boot::WifiCredentials::create(
                    kHomeSsid,
                    textOfLength(boot::kWifiPassphraseMinBytes))
                    .has_value());
    EXPECT_TRUE(boot::WifiCredentials::create(
                    kHomeSsid,
                    textOfLength(boot::kWifiPassphraseMaxBytes))
                    .has_value());
}

/// A passphrase one byte shorter than the minimum is refused.
// uses-cert: stamp GOLD 6E0C-EB04-DEC2-C7D7
TEST(WifiCredentials, RejectsPassphraseShorterThanTheMinimum)
{
    const auto made = boot::WifiCredentials::create(
        kHomeSsid, textOfLength(boot::kWifiPassphraseMinBytes - 1));
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::PassphraseTooShort);
}

/// A passphrase one byte longer than the maximum is refused.
// uses-cert: stamp GOLD ECB4-D80C-52EC-7589
TEST(WifiCredentials, RejectsPassphraseLongerThanTheMaximum)
{
    const auto made = boot::WifiCredentials::create(
        kHomeSsid, textOfLength(boot::kWifiPskHexDigits + 1));
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::PassphraseTooLong);
}

/// A key of 64 hex digits is accepted and kept whole.
// uses-cert: stamp GOLD BCB1-5A55-4329-636C
TEST(WifiCredentials, KeepsAHexKeyWhole)
{
    const auto made = boot::WifiCredentials::create(kHomeSsid, kHexKey);
    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->password().reveal().size(), boot::kWifiPskHexDigits);
    EXPECT_EQ(made->password().reveal(), kHexKey);
}

/// As long as a key, a text with any other character is refused: the bytes
/// on either side of each hex range are tried.
// uses-cert: stamp GOLD 7652-7C0C-3CF6-9065
TEST(WifiCredentials, RejectsAKeyLongTextThatIsNotHex)
{
    for (const char wrong : std::string("/:@G`g ")) {
        std::string text = kHexKey;
        text.back() = wrong;
        const auto made = boot::WifiCredentials::create(kHomeSsid, text);
        ASSERT_FALSE(made.has_value()) << wrong;
        EXPECT_EQ(made.error(), boot::CredError::PassphraseNotHex);
    }
}

/// The accepted values come back unchanged.
// uses-cert: stamp GOLD 0921-FAC4-B328-852E
TEST(WifiCredentials, KeepsNetworkNameAndPassword)
{
    const auto made =
        boot::WifiCredentials::create(kHomeSsid, kHomePassphrase);
    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->ssid(), kHomeSsid);
    EXPECT_EQ(made->password().reveal(), kHomePassphrase);
}

/// The password type has no text form, so it cannot reach a log by mistake.
// uses-cert: stamp GOLD 24B1-F227-0F20-E6D2
TEST(WifiCredentials, SecretPasswordCannotBeWrittenToAStream)
{
    EXPECT_FALSE(Printable<boot::Secret>);
}
