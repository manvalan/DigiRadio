// uses-cert: stamp-file GOLD BDEA-E4AC-3E40-6DBB
/// @file
/// Tests of the limits of the safe image and of the comparison of networks.
#include <gtest/gtest.h>

#include <string>

#include "boot/safe_copy_credentials.hpp"
#include "boot/safe_mirror_constants.hpp"
#include "test_constants.hpp"

namespace {

using boot::MirrorOutcome;
using boot::SafeCopyCredentials;

/// A text of the given number of bytes.
// uses-cert: stamp GOLD 71BC-4F22-24F1-323D
std::string bytes(std::size_t count)
{
    return std::string(count, 'a');
}

/// True when the safe image can take the network.
// uses-cert: stamp GOLD 1445-D03E-CA51-464F
bool fits(const std::string& ssid, const std::string& password)
{
    return SafeCopyCredentials::make(ssid, password).has_value();
}

/// Why the safe image cannot take the network.
// uses-cert: stamp GOLD 87DE-F528-C0EE-787C
MirrorOutcome refusal(const std::string& ssid, const std::string& password)
{
    return SafeCopyCredentials::make(ssid, password).error();
}

/// Credentials of the station, built from valid texts.
// uses-cert: stamp GOLD 7734-89F7-C9D8-A418
boot::WifiCredentials network(const std::string& ssid,
                              const std::string& password)
{
    return *boot::WifiCredentials::create(ssid, password);
}

const std::string kPass = bytes(boot_test::kShortestSafePass);

}  // namespace

// uses-cert: stamp GOLD D2D2-86BE-EBAE-3FA5
TEST(SafeCopyCredentials, TheSettleTimeIsThirtySeconds)
{
    EXPECT_EQ(boot::kMirrorSettle, boot_test::kExpectedSettle);
}

// uses-cert: stamp GOLD 29C5-4DCC-8018-1BC2
TEST(SafeCopyCredentials, TheNameIsOneToThirtyOneBytes)
{
    EXPECT_TRUE(fits(bytes(1), kPass));
    EXPECT_TRUE(fits(bytes(boot_test::kLongestSafeSsid), kPass));
    EXPECT_FALSE(fits("", kPass));
    EXPECT_FALSE(fits(bytes(boot_test::kLongestSafeSsid + 1), kPass));
}

// uses-cert: stamp GOLD 019D-F5F5-FC41-99D0
TEST(SafeCopyCredentials, ThePasswordIsEightToSixtyThreeBytes)
{
    EXPECT_TRUE(fits("net", bytes(boot_test::kLongestSafePass)));
    EXPECT_FALSE(fits("net", bytes(boot_test::kLongestSafePass + 1)));
    EXPECT_FALSE(fits("net", bytes(boot_test::kShortestSafePass - 1)));
}

// uses-cert: stamp GOLD 3E7A-9DEC-ECB0-FE21
TEST(SafeCopyCredentials, AnOpenNetworkFits)
{
    const auto open = SafeCopyCredentials::make("net", "");

    ASSERT_TRUE(open.has_value());
    EXPECT_TRUE(open->network().password().reveal().empty());
}

// uses-cert: stamp GOLD 6F47-062B-5B10-BA39
TEST(SafeCopyCredentials, ANulByteDoesNotFit)
{
    const std::string name{'a', '\0', 'b'};
    std::string pass = kPass;
    pass.back() = '\0';

    EXPECT_FALSE(fits(name, kPass));
    EXPECT_FALSE(fits("net", pass));
}

// uses-cert: stamp GOLD 5CB6-E21A-5F4E-C4F1
TEST(SafeCopyCredentials, ALongNameIsToldAsSuch)
{
    const auto name = bytes(boot_test::kLongestSafeSsid + 1);

    EXPECT_EQ(refusal(name, kPass), MirrorOutcome::SsidTooLong);
}

// uses-cert: stamp GOLD 8AC5-7F70-8745-FA05
TEST(SafeCopyCredentials, AKeyOfSixtyFourBytesIsToldAsSuch)
{
    const auto key = bytes(boot_test::kLongestSafePass + 1);

    EXPECT_EQ(refusal("net", key), MirrorOutcome::KeyIsHex64);
}

// uses-cert: stamp GOLD 7CD9-3D01-E801-173E
TEST(SafeCopyCredentials, TheNameIsToldBeforeTheKey)
{
    const auto name = bytes(boot_test::kLongestSafeSsid + 1);
    const auto key = bytes(boot_test::kLongestSafePass + 1);

    EXPECT_EQ(refusal(name, key), MirrorOutcome::SsidTooLong);
}

// uses-cert: stamp GOLD A7B7-19C2-F4D2-E0AE
TEST(SafeCopyCredentials, AnyOtherRefusalIsToldAsUnfit)
{
    const std::string nul{'a', '\0', 'b'};

    EXPECT_EQ(refusal(nul, kPass), MirrorOutcome::Unfit);
    EXPECT_EQ(refusal("", kPass), MirrorOutcome::Unfit);
    EXPECT_EQ(refusal("net", bytes(boot_test::kShortestSafePass - 1)),
              MirrorOutcome::Unfit);
    EXPECT_EQ(refusal("net", bytes(boot_test::kLongestSafePass + 2)),
              MirrorOutcome::Unfit);
}

// uses-cert: stamp GOLD 9D43-D52E-B3D3-B51F
TEST(SafeCopyCredentials, KeepsTheNameAndThePassword)
{
    const auto made = SafeCopyCredentials::make("net", kPass);

    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->network().ssid(), "net");
    EXPECT_EQ(made->network().password().reveal(), kPass);
}

// uses-cert: stamp GOLD 16FE-6054-4FE5-A4B1
TEST(SameNetwork, NameAndPasswordMustBothMatch)
{
    const auto home = network("net", kPass);

    EXPECT_TRUE(boot::sameNetwork(home, network("net", kPass)));
    EXPECT_FALSE(boot::sameNetwork(home, network("other", kPass)));
    EXPECT_FALSE(boot::sameNetwork(home, network("net", "")));
}
