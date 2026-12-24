// uses-cert: stamp-file GOLD 7653-7ED4-441E-3F4A
/// @file
/// The name and the passphrase of the access point.

#include <gtest/gtest.h>

#include <string>

#include "ap_test_constants.hpp"
#include "setup_ap/ap_passphrase.hpp"
#include "setup_ap/ap_ssid.hpp"

namespace {

using setup_ap::ApPassphrase;
using setup_ap::ApPassphraseError;
using setup_ap::ApSsid;
namespace values = setup_ap_test;

/// The name of a board with these address bytes.
// uses-cert: stamp GOLD 3BB4-65F5-4AA0-BABD
std::string nameOf(const values::MacBytes& raw)
{
    return std::string(ApSsid::forBoard(core::MacAddress(raw)).text());
}

/// Why a passphrase of this many bytes is refused or what it keeps.
// uses-cert: stamp GOLD 91D1-2D4A-F033-6E38
std::size_t keptBytes(std::size_t bytes)
{
    const auto made = ApPassphrase::make(std::string(bytes, 'a'));
    return made ? made->secret().view().size() : 0;
}

// uses-cert: stamp GOLD 97BA-5B3F-24C2-100D
TEST(ApSsidTest, EndsWithTheLastTwoBytesInUpperCaseHexadecimal)
{
    EXPECT_EQ(nameOf(values::kMac), "DigiRadio-CC4D");
}

// uses-cert: stamp GOLD 2B9F-B1C6-CD62-818B
TEST(ApSsidTest, KeepsTheLeadingZeros)
{
    EXPECT_EQ(nameOf(values::kMacWithZeros), "DigiRadio-000A");
}

// uses-cert: stamp GOLD 9EBC-7BB6-0499-A681
TEST(ApPassphraseTest, RefusesATextShorterThanWpa2Allows)
{
    const auto made = ApPassphrase::make(values::kTooShortPassphrase);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), ApPassphraseError::TooShort);
}

// uses-cert: stamp GOLD CE6F-2F6E-7781-E5E1
TEST(ApPassphraseTest, AcceptsTheShortestAndTheLongestText)
{
    const auto shortest = ApPassphrase::make(values::kShortestPassphrase);
    ASSERT_TRUE(shortest.has_value());
    EXPECT_EQ(shortest->secret().view(), values::kShortestPassphrase);
    EXPECT_EQ(keptBytes(values::kLongestBytes), values::kLongestBytes);
}

// uses-cert: stamp GOLD BB41-1526-09B3-9F65
TEST(ApPassphraseTest, RefusesATextLongerThanWpa2Allows)
{
    const auto made =
        ApPassphrase::make(std::string(values::kTooLongBytes, 'a'));
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), ApPassphraseError::TooLong);
}

}  // namespace
