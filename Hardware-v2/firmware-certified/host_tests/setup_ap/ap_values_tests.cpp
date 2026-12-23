// uses-cert: stamp-file GOLD EC25-E80A-03BE-AD57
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
// uses-cert: stamp GOLD BAF5-FB58-3D1D-945B
std::string nameOf(const values::MacBytes& raw)
{
    return std::string(ApSsid::forBoard(core::MacAddress(raw)).text());
}

/// Why a passphrase of this many bytes is refused or what it keeps.
// uses-cert: stamp GOLD 0C12-A1D4-48AC-C4E5
std::size_t keptBytes(std::size_t bytes)
{
    const auto made = ApPassphrase::make(std::string(bytes, 'a'));
    return made ? made->secret().view().size() : 0;
}

// uses-cert: stamp GOLD CD89-0785-31D5-2D61
TEST(ApSsidTest, EndsWithTheLastTwoBytesInUpperCaseHexadecimal)
{
    EXPECT_EQ(nameOf(values::kMac), "DigiRadio-CC4D");
}

// uses-cert: stamp GOLD 6447-4CFA-AEB8-0F58
TEST(ApSsidTest, KeepsTheLeadingZeros)
{
    EXPECT_EQ(nameOf(values::kMacWithZeros), "DigiRadio-000A");
}

// uses-cert: stamp GOLD 47A4-0166-7187-8FB6
TEST(ApPassphraseTest, RefusesATextShorterThanWpa2Allows)
{
    const auto made = ApPassphrase::make(values::kTooShortPassphrase);
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), ApPassphraseError::TooShort);
}

// uses-cert: stamp GOLD 4E4D-D2D7-D929-4056
TEST(ApPassphraseTest, AcceptsTheShortestAndTheLongestText)
{
    const auto shortest = ApPassphrase::make(values::kShortestPassphrase);
    ASSERT_TRUE(shortest.has_value());
    EXPECT_EQ(shortest->secret().view(), values::kShortestPassphrase);
    EXPECT_EQ(keptBytes(values::kLongestBytes), values::kLongestBytes);
}

// uses-cert: stamp GOLD 6122-183D-1B95-60FC
TEST(ApPassphraseTest, RefusesATextLongerThanWpa2Allows)
{
    const auto made =
        ApPassphrase::make(std::string(values::kTooLongBytes, 'a'));
    ASSERT_FALSE(made.has_value());
    EXPECT_EQ(made.error(), ApPassphraseError::TooLong);
}

}  // namespace
