// uses-cert: stamp-file GOLD BFC7-3BBC-2B58-6F46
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
// uses-cert: stamp GOLD 759A-D696-3C5B-DADE
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'x');
}

/// True when a value of type T can be written to a stream.
template <typename T>
// uses-cert: stamp GOLD C1D2-A82E-6CFA-C047
concept Printable = requires(std::ostringstream& out, const T& value) {
    out << value;
};

}  // namespace

/// A network name of one byte and one of the maximum length are accepted.
// uses-cert: stamp GOLD 0CDE-FD78-ADC2-86B1
TEST(WifiCredentials, AcceptsSsidOfOneAndMaximumBytes)
{
    EXPECT_TRUE(boot::WifiCredentials::create(textOfLength(1), "").has_value());
    EXPECT_TRUE(boot::WifiCredentials::create(
                    textOfLength(boot::kWifiSsidMaxBytes), "")
                    .has_value());
}

/// A network name with no bytes is refused.
// uses-cert: stamp GOLD 2C14-0C99-A755-48ED
TEST(WifiCredentials, RejectsEmptySsid)
{
    const auto made = boot::WifiCredentials::create("", kHomePassphrase);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::SsidEmpty);
}

/// A network name longer than the maximum is refused.
// uses-cert: stamp GOLD 1D7A-6C97-D087-9C47
TEST(WifiCredentials, RejectsSsidLongerThanTheMaximum)
{
    const auto made = boot::WifiCredentials::create(
        textOfLength(boot::kWifiSsidMaxBytes + 1), kHomePassphrase);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::SsidTooLong);
}

/// An open network has an empty password, which is accepted.
// uses-cert: stamp GOLD F779-7E6E-D2ED-51D7
TEST(WifiCredentials, AcceptsEmptyPasswordForOpenNetwork)
{
    const auto made = boot::WifiCredentials::create(kHomeSsid, "");
    ASSERT_TRUE(made.has_value());
    EXPECT_TRUE(made->password().reveal().empty());
}

/// Passphrases of the minimum and of the maximum length are accepted.
// uses-cert: stamp GOLD A605-7A6B-0C1E-1359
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
// uses-cert: stamp GOLD FF32-A9F2-F766-C722
TEST(WifiCredentials, RejectsPassphraseShorterThanTheMinimum)
{
    const auto made = boot::WifiCredentials::create(
        kHomeSsid, textOfLength(boot::kWifiPassphraseMinBytes - 1));
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::PassphraseTooShort);
}

/// A passphrase one byte longer than the maximum is refused.
// uses-cert: stamp GOLD 2A7A-7FEE-0923-4457
TEST(WifiCredentials, RejectsPassphraseLongerThanTheMaximum)
{
    const auto made = boot::WifiCredentials::create(
        kHomeSsid, textOfLength(boot::kWifiPskHexDigits + 1));
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::PassphraseTooLong);
}

/// A key of 64 hex digits is accepted and kept whole.
// uses-cert: stamp GOLD D8EF-927D-F989-C865
TEST(WifiCredentials, KeepsAHexKeyWhole)
{
    const auto made = boot::WifiCredentials::create(kHomeSsid, kHexKey);
    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->password().reveal().size(), boot::kWifiPskHexDigits);
    EXPECT_EQ(made->password().reveal(), kHexKey);
}

/// As long as a key, a text with any other character is refused: the bytes
/// on either side of each hex range are tried.
// uses-cert: stamp GOLD C432-928B-E818-E5BB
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

/// A passphrase may use every printable ASCII character, space and tilde
/// included.
// uses-cert: stamp GOLD DF75-D920-8B4E-C7CD
TEST(WifiCredentials, AcceptsTheEndsOfPrintableAscii)
{
    EXPECT_TRUE(
        boot::WifiCredentials::create(kHomeSsid, " ~ ~ ~ ~").has_value());
}

/// A control byte, DEL or a byte outside ASCII is refused.
// uses-cert: stamp GOLD F540-EBCE-E259-7B26
TEST(WifiCredentials, RejectsAPassphraseThatIsNotPrintableAscii)
{
    for (const char wrong : std::string("\x1f\x7f\x80\t")) {
        const std::string text = textOfLength(
                                     boot::kWifiPassphraseMinBytes) +
                                 wrong;
        const auto made = boot::WifiCredentials::create(kHomeSsid, text);
        ASSERT_FALSE(made.has_value());
        EXPECT_EQ(made.error(), boot::CredError::PassphraseNotPrintable);
    }
}

/// The accepted values come back unchanged.
// uses-cert: stamp GOLD 6293-933F-B90C-418E
TEST(WifiCredentials, KeepsNetworkNameAndPassword)
{
    const auto made =
        boot::WifiCredentials::create(kHomeSsid, kHomePassphrase);
    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->ssid(), kHomeSsid);
    EXPECT_EQ(made->password().reveal(), kHomePassphrase);
}

/// The password type has no text form, so it cannot reach a log by mistake.
// uses-cert: stamp GOLD 3F7D-E926-6BD0-0895
TEST(WifiCredentials, SecretPasswordCannotBeWrittenToAStream)
{
    EXPECT_FALSE(Printable<boot::Secret>);
}
