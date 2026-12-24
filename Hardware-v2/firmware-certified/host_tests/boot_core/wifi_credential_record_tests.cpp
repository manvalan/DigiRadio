// uses-cert: stamp-file GOLD 636E-3566-EA7D-6578
/// @file
/// Host tests of the stored form of the Wi-Fi credentials: one record that is
/// written whole and read back checked.

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "boot/wifi_credential_record.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot/wifi_record_constants.hpp"

namespace {

/// Plainly fake credentials.
constexpr char kSsid[] = "test-ssid";
constexpr char kPassphrase[] = "fake-pass-for-tests";

/// The credentials of the tests.
// uses-cert: stamp GOLD ADA4-70D4-16C0-E714
boot::WifiCredentials credentials()
{
    return boot::WifiCredentials::create(kSsid, kPassphrase).value();
}

}  // namespace

/// What is encoded decodes to the same credentials.
// uses-cert: stamp GOLD 5472-2CE1-A211-B3DF
TEST(WifiCredentialRecord, RoundTrip)
{
    const auto bytes = boot::encodeWifiCredentials(credentials());

    const auto decoded = boot::decodeWifiCredentials(bytes);

    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->ssid(), kSsid);
    EXPECT_EQ(decoded->password().reveal(), kPassphrase);
}

/// An open network (empty passphrase) survives the round trip.
// uses-cert: stamp GOLD 3727-C337-3347-91E9
TEST(WifiCredentialRecord, OpenNetworkRoundTrip)
{
    const auto open = boot::WifiCredentials::create(kSsid, "").value();

    const auto decoded =
        boot::decodeWifiCredentials(boot::encodeWifiCredentials(open));

    ASSERT_TRUE(decoded);
    EXPECT_TRUE(decoded->password().reveal().empty());
}

/// A record cut anywhere is refused, never read past its end.
// uses-cert: stamp GOLD 51B3-18EC-881B-CBAC
TEST(WifiCredentialRecord, TruncatedRecordIsRefused)
{
    const auto bytes = boot::encodeWifiCredentials(credentials());

    for (std::size_t length = 0; length < bytes.size(); ++length) {
        const std::vector<std::uint8_t> cut(bytes.begin(),
                                            bytes.begin() + length);
        EXPECT_FALSE(boot::decodeWifiCredentials(cut));
    }
}

/// Extra bytes after the record, or a version that is not ours, are refused.
// uses-cert: stamp GOLD B153-760F-C202-16D5
TEST(WifiCredentialRecord, TrailingBytesAndOtherVersionsAreRefused)
{
    auto bytes = boot::encodeWifiCredentials(credentials());
    auto longer = bytes;
    longer.push_back(0);
    bytes[0] = static_cast<std::uint8_t>(bytes[0] + 1);

    EXPECT_FALSE(boot::decodeWifiCredentials(longer));
    EXPECT_FALSE(boot::decodeWifiCredentials(bytes));
}

/// The values that were stored are checked again by the rules of the
/// credentials: an empty network name inside a well-formed record is refused.
// uses-cert: stamp GOLD 7E52-8304-B873-620B
TEST(WifiCredentialRecord, ValuesAreCheckedAgain)
{
    auto bytes = boot::encodeWifiCredentials(credentials());
    bytes[1] = 0;
    bytes.erase(bytes.begin() + boot::kWifiRecordHeaderBytes,
                bytes.begin() + boot::kWifiRecordHeaderBytes +
                    std::string_view(kSsid).size());

    EXPECT_FALSE(boot::decodeWifiCredentials(bytes));
}
