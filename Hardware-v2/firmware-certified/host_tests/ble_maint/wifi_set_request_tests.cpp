// uses-cert: stamp-file GOLD 68D5-8950-A099-17BC
/// @file
/// Host tests of the Wi-Fi settings request: a small JSON object turns into
/// valid boot::WifiCredentials, or into an error that never holds the text.

#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

#include <gtest/gtest.h>

#include "ble_maint/wifi_set_request.hpp"
#include "boot/wifi_constants.hpp"

namespace {

using ble_maint::WifiSetError;

/// Network name and passphrase that are valid and plainly fake.
constexpr char kSsid[] = "test-ssid";
constexpr char kPassphrase[] = "fake-pass-for-tests";

/// Text of the given length made of the letter a.
// uses-cert: stamp GOLD 5769-CCBF-365C-7BBF
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'a');
}

/// Request body with the given values, escaped by the caller when needed.
// uses-cert: stamp GOLD 4E0C-F45F-C1D5-3F93
std::string body(std::string_view ssid, std::string_view password)
{
    return "{\"ssid\":\"" + std::string(ssid) + "\",\"password\":\"" +
           std::string(password) + "\"}";
}

/// The reason a body is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD 669C-3A64-DEEB-F4A5
std::optional<WifiSetError> refusalOf(const std::string& json)
{
    const auto parsed = ble_maint::parseWifiSet(json);
    if (parsed) {
        return std::nullopt;
    }
    return parsed.error().error;
}

}  // namespace

// The error carries no text at all, so it cannot leak a password.
static_assert(std::is_enum_v<WifiSetError>);

// uses-cert: stamp GOLD A1EC-C771-93FD-8798
TEST(WifiSetRequest, ValidBodyGivesTheCredentials)
{
    const auto parsed = ble_maint::parseWifiSet(body(kSsid, kPassphrase));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->ssid(), kSsid);
    EXPECT_EQ(parsed->password().reveal(), kPassphrase);
}

// uses-cert: stamp GOLD 0B54-FDD6-E61D-B8A5
TEST(WifiSetRequest, SpacesAndKeyOrderDoNotMatter)
{
    const std::string json = std::string("  { \"password\" : \"") +
                             kPassphrase + "\" , \"ssid\" : \"" + kSsid +
                             "\" }  ";
    const auto parsed = ble_maint::parseWifiSet(json);
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->ssid(), kSsid);
}

// uses-cert: stamp GOLD 5CDD-1435-7905-1A99
TEST(WifiSetRequest, EmptyPassphraseIsAnOpenNetwork)
{
    EXPECT_FALSE(refusalOf(body(kSsid, "")).has_value());
}

// uses-cert: stamp GOLD 152E-6658-C31F-D541
TEST(WifiSetRequest, QuoteAndBackslashEscapesAreRead)
{
    const auto parsed = ble_maint::parseWifiSet(
        body("a\\\"b\\\\c", kPassphrase));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->ssid(), "a\"b\\c");
}

// uses-cert: stamp GOLD 19B5-FE42-5B61-6FED
TEST(WifiSetRequest, OtherEscapesAreMalformed)
{
    EXPECT_EQ(refusalOf(body("a\\nb", kPassphrase)), WifiSetError::Malformed);
}

// uses-cert: stamp GOLD AE3D-D479-83D0-F66A
TEST(WifiSetRequest, EmptyNetworkNameIsRejectedByTheCredentialRules)
{
    const auto parsed = ble_maint::parseWifiSet(body("", kPassphrase));
    ASSERT_FALSE(parsed.has_value());
    EXPECT_EQ(parsed.error().error, WifiSetError::Rejected);
    EXPECT_EQ(parsed.error().rejection, boot::CredError::SsidEmpty);
}

// uses-cert: stamp GOLD A126-D652-5381-8541
TEST(WifiSetRequest, TooLongNetworkNameIsRejected)
{
    const auto parsed = ble_maint::parseWifiSet(
        body(textOfLength(boot::kWifiSsidMaxBytes + 1), kPassphrase));
    ASSERT_FALSE(parsed.has_value());
    EXPECT_EQ(parsed.error().rejection, boot::CredError::SsidTooLong);
}

// uses-cert: stamp GOLD CB1E-01D5-3B55-DB3B
TEST(WifiSetRequest, PassphraseLengthLimitsAreTheWpa2Ones)
{
    EXPECT_FALSE(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPassphraseMinBytes))).has_value());
    EXPECT_FALSE(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPassphraseMaxBytes))).has_value());
    EXPECT_EQ(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPassphraseMinBytes - 1))), WifiSetError::Rejected);
    EXPECT_EQ(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPassphraseMaxBytes + 1))), WifiSetError::Rejected);
}

// uses-cert: stamp GOLD F46D-7E0D-96A2-BFC6
TEST(WifiSetRequest, MissingKeysAreReportedApart)
{
    EXPECT_EQ(refusalOf(std::string("{\"password\":\"") + kPassphrase + "\"}"),
              WifiSetError::MissingSsid);
    EXPECT_EQ(refusalOf(std::string("{\"ssid\":\"") + kSsid + "\"}"),
              WifiSetError::MissingPassphrase);
}

// uses-cert: stamp GOLD 07D3-9731-074A-AE56
TEST(WifiSetRequest, BrokenJsonIsMalformed)
{
    for (const char* json :
         {"", "{", "[]", "{\"ssid\":\"x", "{\"ssid\" \"x\"}",
          "{\"ssid\":\"x\",}", "{\"ssid\":1}", "null"}) {
        EXPECT_EQ(refusalOf(json), WifiSetError::Malformed) << json;
    }
}

// uses-cert: stamp GOLD 12E1-83E1-0912-7606
TEST(WifiSetRequest, TrailingTextAfterTheObjectIsMalformed)
{
    EXPECT_EQ(refusalOf(body(kSsid, kPassphrase) + "x"),
              WifiSetError::Malformed);
}

// uses-cert: stamp GOLD 8A2F-2785-8A46-C299
TEST(WifiSetRequest, DuplicateKeyIsMalformed)
{
    const std::string json = std::string("{\"ssid\":\"") + kSsid +
                             "\",\"ssid\":\"other\",\"password\":\"" +
                             kPassphrase + "\"}";
    EXPECT_EQ(refusalOf(json), WifiSetError::Malformed);
}

// uses-cert: stamp GOLD F016-723A-57C8-D4BA
TEST(WifiSetRequest, UnknownKeyIsMalformed)
{
    const std::string json = std::string("{\"ssid\":\"") + kSsid +
                             "\",\"password\":\"" + kPassphrase +
                             "\",\"extra\":\"x\"}";
    EXPECT_EQ(refusalOf(json), WifiSetError::Malformed);
}
