// uses-cert: stamp-file GOLD 8FC2-F188-E340-115D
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
// uses-cert: stamp GOLD F832-8448-92B0-6226
std::string bytes(std::size_t count)
{
    return std::string(count, 'a');
}

/// True when the safe image can take the network.
// uses-cert: stamp GOLD C45F-FD3A-1717-D8B1
bool fits(const std::string& ssid, const std::string& password)
{
    return SafeCopyCredentials::make(ssid, password).has_value();
}

/// Why the safe image cannot take the network.
// uses-cert: stamp GOLD 7D7E-1048-FF9A-9347
MirrorOutcome refusal(const std::string& ssid, const std::string& password)
{
    return SafeCopyCredentials::make(ssid, password).error();
}

/// Credentials of the station, built from valid texts.
// uses-cert: stamp GOLD 9759-6C1F-2D58-774C
boot::WifiCredentials network(const std::string& ssid,
                              const std::string& password)
{
    return *boot::WifiCredentials::create(ssid, password);
}

const std::string kPass = bytes(boot_test::kShortestSafePass);

}  // namespace

// uses-cert: stamp GOLD 2EE1-8CEA-30DF-B81F
TEST(SafeCopyCredentials, TheSettleTimeIsThirtySeconds)
{
    EXPECT_EQ(boot::kMirrorSettle, boot_test::kExpectedSettle);
}

// uses-cert: stamp GOLD 7E1C-02FD-F919-1071
TEST(SafeCopyCredentials, TheNameIsOneToThirtyOneBytes)
{
    EXPECT_TRUE(fits(bytes(1), kPass));
    EXPECT_TRUE(fits(bytes(boot_test::kLongestSafeSsid), kPass));
    EXPECT_FALSE(fits("", kPass));
    EXPECT_FALSE(fits(bytes(boot_test::kLongestSafeSsid + 1), kPass));
}

// uses-cert: stamp GOLD F969-E945-7C75-DD96
TEST(SafeCopyCredentials, ThePasswordIsEightToSixtyThreeBytes)
{
    EXPECT_TRUE(fits("net", bytes(boot_test::kLongestSafePass)));
    EXPECT_FALSE(fits("net", bytes(boot_test::kLongestSafePass + 1)));
    EXPECT_FALSE(fits("net", bytes(boot_test::kShortestSafePass - 1)));
}

// uses-cert: stamp GOLD 02F7-A96B-2EB0-C468
TEST(SafeCopyCredentials, AnOpenNetworkFits)
{
    const auto open = SafeCopyCredentials::make("net", "");

    ASSERT_TRUE(open.has_value());
    EXPECT_TRUE(open->network().password().reveal().empty());
}

// uses-cert: stamp GOLD 1C67-5D36-936E-4578
TEST(SafeCopyCredentials, ANulByteDoesNotFit)
{
    const std::string name{'a', '\0', 'b'};
    std::string pass = kPass;
    pass.back() = '\0';

    EXPECT_FALSE(fits(name, kPass));
    EXPECT_FALSE(fits("net", pass));
}

// uses-cert: stamp GOLD CF32-3E46-4869-00A3
TEST(SafeCopyCredentials, ALongNameIsToldAsSuch)
{
    const auto name = bytes(boot_test::kLongestSafeSsid + 1);

    EXPECT_EQ(refusal(name, kPass), MirrorOutcome::SsidTooLong);
}

// uses-cert: stamp GOLD C6CE-DCE7-0F09-D4AB
TEST(SafeCopyCredentials, AKeyOfSixtyFourBytesIsToldAsSuch)
{
    const auto key = bytes(boot_test::kLongestSafePass + 1);

    EXPECT_EQ(refusal("net", key), MirrorOutcome::KeyIsHex64);
}

// uses-cert: stamp GOLD F115-465B-C178-6FCC
TEST(SafeCopyCredentials, TheNameIsToldBeforeTheKey)
{
    const auto name = bytes(boot_test::kLongestSafeSsid + 1);
    const auto key = bytes(boot_test::kLongestSafePass + 1);

    EXPECT_EQ(refusal(name, key), MirrorOutcome::SsidTooLong);
}

// uses-cert: stamp GOLD E708-510F-A4E5-0462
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

// uses-cert: stamp GOLD 239C-E6FB-60EA-8308
TEST(SafeCopyCredentials, KeepsTheNameAndThePassword)
{
    const auto made = SafeCopyCredentials::make("net", kPass);

    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(made->network().ssid(), "net");
    EXPECT_EQ(made->network().password().reveal(), kPass);
}

// uses-cert: stamp GOLD FD41-D2D4-CA73-D239
TEST(SameNetwork, NameAndPasswordMustBothMatch)
{
    const auto home = network("net", kPass);

    EXPECT_TRUE(boot::sameNetwork(home, network("net", kPass)));
    EXPECT_FALSE(boot::sameNetwork(home, network("other", kPass)));
    EXPECT_FALSE(boot::sameNetwork(home, network("net", "")));
}
