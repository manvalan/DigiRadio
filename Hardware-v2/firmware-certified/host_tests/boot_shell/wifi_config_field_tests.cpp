// uses-cert: stamp-file GOLD 53B1-79EA-4776-09A5
/// @file
/// Host tests of the copy of SSID and passphrase into the driver fields.

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string>

#include <gtest/gtest.h>

#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/wifi_config_field.hpp"
#include "shell_test_constants.hpp"

namespace {

using SsidField =
    std::array<std::uint8_t, boot_shell_test::kSsidFieldBytes>;
using PassField =
    std::array<std::uint8_t, boot_shell_test::kPassphraseFieldBytes>;

/// A field in which no byte has been written by a copy.
template <class Field>
// uses-cert: stamp GOLD 463C-39AE-1C2B-04B6
Field unwritten()
{
    Field field{};
    field.fill(boot_shell_test::kUnwrittenByte);
    return field;
}

/// The text of the first bytes of a field.
// uses-cert: stamp GOLD ECB1-A24D-4B81-7E35
std::string textOf(std::span<const std::uint8_t> bytes)
{
    return std::string(bytes.begin(), bytes.end());
}

/// A pre-shared key of 64 hex digits.
constexpr char kHexKey[] =
    "0123456789abcdef0123456789ABCDEF0123456789abcdef0123456789ABCDEF";

/// The two driver fields after the copy of the given credentials.
// uses-cert: stamp GOLD A1C0-A59B-9787-0C08
struct Fields {
    SsidField ssid = unwritten<SsidField>();
    PassField password = unwritten<PassField>();
};

/// Fields filled from credentials that the rules accept.
// uses-cert: stamp GOLD DC33-1D2D-E6E3-1020
Fields filledWith(const std::string& ssid, const std::string& password)
{
    const auto made = boot::WifiCredentials::create(ssid, password);
    EXPECT_TRUE(made.has_value());
    Fields fields;
    if (made) {
        boot_shell::fillCredentialFields(fields.ssid, fields.password,
                                         made->ssid(),
                                         made->password().reveal());
    }
    return fields;
}

/// True when every byte is zero.
// uses-cert: stamp GOLD 23D2-C1AE-15F1-CC31
bool allZero(std::span<const std::uint8_t> bytes)
{
    return std::ranges::all_of(bytes, [](std::uint8_t b) { return b == 0; });
}

}  // namespace

/// An SSID as long as the field arrives whole, with no terminator.
// uses-cert: stamp GOLD E39A-6DF2-2728-0395
TEST(WifiConfigField, AnSsidOfMaximumBytesArrivesWhole)
{
    const std::string ssid =
        std::string(boot::kWifiSsidMaxBytes - 1, 'a') + 'z';
    ASSERT_TRUE(boot::WifiCredentials::create(ssid, "").has_value());
    auto field = unwritten<SsidField>();
    boot_shell::fillWholeField(field, ssid);
    EXPECT_EQ(textOf(field), ssid);
}

/// An SSID of one byte is followed by zeros only.
// uses-cert: stamp GOLD 79ED-7B99-BCF7-C47A
TEST(WifiConfigField, AnSsidOfOneByteIsFollowedByZeros)
{
    auto field = unwritten<SsidField>();
    boot_shell::fillWholeField(field, "x");
    EXPECT_EQ(field.front(), 'x');
    EXPECT_TRUE(allZero(std::span(field).subspan(1)));
}

/// An SSID longer than the field is refused before any copy.
// uses-cert: stamp GOLD 16CF-AC23-68BF-2336
TEST(WifiConfigField, AnSsidLongerThanTheMaximumIsRefused)
{
    const std::string ssid(boot::kWifiSsidMaxBytes + 1, 'a');
    const auto made = boot::WifiCredentials::create(ssid, "");
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), boot::CredError::SsidTooLong);
}

/// The copy never writes past the field it was given.
// uses-cert: stamp GOLD 8253-D2C0-250C-2BD9
TEST(WifiConfigField, ALongerTextStopsAtTheEndOfTheField)
{
    auto field = unwritten<PassField>();
    const std::span<std::uint8_t> half =
        std::span(field).first(boot_shell_test::kSsidFieldBytes);
    boot_shell::fillWholeField(
        half, std::string(boot_shell_test::kPassphraseFieldBytes, 'a'));
    EXPECT_EQ(textOf(half), std::string(half.size(), 'a'));
    EXPECT_EQ(field[half.size()], boot_shell_test::kUnwrittenByte);
}

/// A key of 64 hex digits fills the password field, with no byte lost.
// uses-cert: stamp GOLD FCE3-4B02-CDEC-A66C
TEST(WifiConfigField, AHexKeyFillsThePasswordField)
{
    const Fields fields = filledWith("net", kHexKey);

    EXPECT_EQ(textOf(fields.password), kHexKey);
}

/// The longest passphrase arrives whole and ends with its terminator.
// uses-cert: stamp GOLD A62A-A987-FE6C-FACA
TEST(WifiConfigField, ThePassphraseKeepsItsTerminator)
{
    const std::string pass(boot::kWifiPassphraseMaxBytes, 'p');

    const Fields fields = filledWith("net", pass);

    EXPECT_EQ(textOf(std::span(fields.password).first(pass.size())), pass);
    EXPECT_EQ(fields.password.back(), 0);
}

/// An SSID of maximum bytes and an open network's empty password: each text
/// lands in its own field.
// uses-cert: stamp GOLD 22CC-92F1-A066-19A5
TEST(WifiConfigField, EachTextLandsInItsOwnField)
{
    const std::string ssid(boot::kWifiSsidMaxBytes, 's');

    const Fields fields = filledWith(ssid, "");

    EXPECT_EQ(textOf(fields.ssid), ssid);
    EXPECT_TRUE(allZero(fields.password));
}
