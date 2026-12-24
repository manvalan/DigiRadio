// uses-cert: stamp-file GOLD 5BDC-6283-C519-10AA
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
// uses-cert: stamp GOLD 613C-C778-2160-82D5
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'a');
}

/// Request body with the given values, escaped by the caller when needed.
// uses-cert: stamp GOLD D62A-5839-73DE-15D0
std::string body(std::string_view ssid, std::string_view password)
{
    return "{\"ssid\":\"" + std::string(ssid) + "\",\"password\":\"" +
           std::string(password) + "\"}";
}

/// The reason a body is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD 0F5E-7B08-7A28-A68B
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

// uses-cert: stamp GOLD 978B-AA8F-FF54-7372
TEST(WifiSetRequest, ValidBodyGivesTheCredentials)
{
    const auto parsed = ble_maint::parseWifiSet(body(kSsid, kPassphrase));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->ssid(), kSsid);
    EXPECT_EQ(parsed->password().reveal(), kPassphrase);
}

// uses-cert: stamp GOLD 4F59-73FC-3A90-5190
TEST(WifiSetRequest, SpacesAndKeyOrderDoNotMatter)
{
    const std::string json = std::string("  { \"password\" : \"") +
                             kPassphrase + "\" , \"ssid\" : \"" + kSsid +
                             "\" }  ";
    const auto parsed = ble_maint::parseWifiSet(json);
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->ssid(), kSsid);
}

// uses-cert: stamp GOLD 399E-5264-037D-1CDC
TEST(WifiSetRequest, EmptyPassphraseIsAnOpenNetwork)
{
    EXPECT_FALSE(refusalOf(body(kSsid, "")).has_value());
}

// uses-cert: stamp GOLD 1E84-125A-4756-6FA4
TEST(WifiSetRequest, QuoteAndBackslashEscapesAreRead)
{
    const auto parsed = ble_maint::parseWifiSet(
        body("a\\\"b\\\\c", kPassphrase));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->ssid(), "a\"b\\c");
}

// uses-cert: stamp GOLD 5D9F-4D3B-26C6-5E0E
TEST(WifiSetRequest, OtherEscapesAreMalformed)
{
    EXPECT_EQ(refusalOf(body("a\\nb", kPassphrase)), WifiSetError::Malformed);
}

// uses-cert: stamp GOLD BB18-0D01-6A9D-087D
TEST(WifiSetRequest, EmptyNetworkNameIsRejectedByTheCredentialRules)
{
    const auto parsed = ble_maint::parseWifiSet(body("", kPassphrase));
    ASSERT_FALSE(parsed.has_value());
    EXPECT_EQ(parsed.error().error, WifiSetError::Rejected);
    EXPECT_EQ(parsed.error().rejection, boot::CredError::SsidEmpty);
}

// uses-cert: stamp GOLD 5C4F-B8EC-B2BB-020C
TEST(WifiSetRequest, TooLongNetworkNameIsRejected)
{
    const auto parsed = ble_maint::parseWifiSet(
        body(textOfLength(boot::kWifiSsidMaxBytes + 1), kPassphrase));
    ASSERT_FALSE(parsed.has_value());
    EXPECT_EQ(parsed.error().rejection, boot::CredError::SsidTooLong);
}

// uses-cert: stamp GOLD 7DA0-93BB-7F7E-7B8D
TEST(WifiSetRequest, PassphraseLengthLimitsAreTheWpa2Ones)
{
    EXPECT_FALSE(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPassphraseMinBytes))).has_value());
    EXPECT_FALSE(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPassphraseMaxBytes))).has_value());
    EXPECT_EQ(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPassphraseMinBytes - 1))), WifiSetError::Rejected);
    EXPECT_EQ(refusalOf(body(kSsid, textOfLength(
        boot::kWifiPskHexDigits + 1))), WifiSetError::Rejected);
}

// uses-cert: stamp GOLD 6C5F-6BFA-57F1-0543
TEST(WifiSetRequest, MissingKeysAreReportedApart)
{
    EXPECT_EQ(refusalOf(std::string("{\"password\":\"") + kPassphrase + "\"}"),
              WifiSetError::MissingSsid);
    EXPECT_EQ(refusalOf(std::string("{\"ssid\":\"") + kSsid + "\"}"),
              WifiSetError::MissingPassphrase);
}

// uses-cert: stamp GOLD CB2A-E7C3-477C-40AA
TEST(WifiSetRequest, BrokenJsonIsMalformed)
{
    for (const char* json :
         {"", "{", "[]", "{\"ssid\":\"x", "{\"ssid\" \"x\"}",
          "{\"ssid\":\"x\",}", "{\"ssid\":1}", "null"}) {
        EXPECT_EQ(refusalOf(json), WifiSetError::Malformed) << json;
    }
}

// uses-cert: stamp GOLD 5F03-E16C-5136-2523
TEST(WifiSetRequest, TrailingTextAfterTheObjectIsMalformed)
{
    EXPECT_EQ(refusalOf(body(kSsid, kPassphrase) + "x"),
              WifiSetError::Malformed);
}

// uses-cert: stamp GOLD E495-69B9-D767-A1D4
TEST(WifiSetRequest, DuplicateKeyIsMalformed)
{
    const std::string json = std::string("{\"ssid\":\"") + kSsid +
                             "\",\"ssid\":\"other\",\"password\":\"" +
                             kPassphrase + "\"}";
    EXPECT_EQ(refusalOf(json), WifiSetError::Malformed);
}

// uses-cert: stamp GOLD 299D-6027-2CB0-6BB0
TEST(WifiSetRequest, UnknownKeyIsMalformed)
{
    const std::string json = std::string("{\"ssid\":\"") + kSsid +
                             "\",\"password\":\"" + kPassphrase +
                             "\",\"extra\":\"x\"}";
    EXPECT_EQ(refusalOf(json), WifiSetError::Malformed);
}
