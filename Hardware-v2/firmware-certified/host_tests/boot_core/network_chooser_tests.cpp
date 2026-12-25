// uses-cert: stamp-file GOLD 943C-A0C8-C6B4-1D1D
/// @file
/// Host tests of the choice of the network: the strongest heard, production
/// on a tie, and the turns when none is heard.

#include <array>
#include <optional>

#include <gtest/gtest.h>

#include "boot/network_chooser.hpp"
#include "test_constants.hpp"

namespace {

using boot::CredentialOrigin;

using boot_test::kHeardStrong;
using boot_test::kHeardWeak;

/// A network of this origin, with a name that tells nothing.
// uses-cert: stamp GOLD 84E0-EABC-CC39-D5A6
boot::SavedNetwork saved(CredentialOrigin origin)
{
    return {*boot::WifiCredentials::create("home-net", "a-network-words"),
            origin};
}

/// The production and the safe network, both saved.
// uses-cert: stamp GOLD 47DC-F491-A216-11FD
class NetworkChooserTest : public ::testing::Test {
protected:
    const std::array<boot::SavedNetwork, 2> both_{
        saved(CredentialOrigin::Production),
        saved(CredentialOrigin::SafeCopy)};
    boot::NetworkChooser chooser_;
};

}  // namespace

/// The stronger one wins, whichever it is.
// uses-cert: stamp GOLD 227C-0A67-873B-8B1B
TEST_F(NetworkChooserTest, TheStrongestHeardWins)
{
    const std::array<boot::HeardNetwork, 2> heard{
        boot::HeardNetwork{CredentialOrigin::Production, kHeardWeak},
        boot::HeardNetwork{CredentialOrigin::SafeCopy, kHeardStrong}};
    EXPECT_EQ(chooser_.choose(both_, heard), CredentialOrigin::SafeCopy);
}

/// A network heard alone wins over a silent production one.
// uses-cert: stamp GOLD 3634-F4D8-04FF-9F25
TEST_F(NetworkChooserTest, TheOnlyHeardWins)
{
    const std::array<boot::HeardNetwork, 1> heard{
        boot::HeardNetwork{CredentialOrigin::SafeCopy, kHeardWeak}};
    EXPECT_EQ(chooser_.choose(both_, heard), CredentialOrigin::SafeCopy);
}

/// With equal signal the production one wins, in any order of hearing.
// uses-cert: stamp GOLD D20C-4A9B-B58C-4E19
TEST_F(NetworkChooserTest, ProductionWinsATie)
{
    const std::array<boot::HeardNetwork, 2> heard{
        boot::HeardNetwork{CredentialOrigin::SafeCopy, kHeardStrong},
        boot::HeardNetwork{CredentialOrigin::Production, kHeardStrong}};
    EXPECT_EQ(chooser_.choose(both_, heard), CredentialOrigin::Production);
}

/// With none heard the networks take turns, one for each look.
// uses-cert: stamp GOLD 9522-1A99-36F6-3AED
TEST_F(NetworkChooserTest, NoneHeardTakesTurns)
{
    EXPECT_EQ(chooser_.choose(both_, {}), CredentialOrigin::Production);
    chooser_.passTurn();
    EXPECT_EQ(chooser_.choose(both_, {}), CredentialOrigin::SafeCopy);
    chooser_.passTurn();
    EXPECT_EQ(chooser_.choose(both_, {}), CredentialOrigin::Production);
}

/// With nothing saved there is nothing to choose.
// uses-cert: stamp GOLD 5183-4E42-4A76-95F7
TEST_F(NetworkChooserTest, NothingSavedChoosesNothing)
{
    EXPECT_EQ(chooser_.choose({}, {}), std::nullopt);
}
