// uses-cert: stamp-file GOLD 7772-25DD-2775-E31A
/// @file
/// Host tests of the choice of the network: the strongest heard, production
/// on a tie, and the turns when none is heard.

#include <array>
#include <cstddef>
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

/// The same name with two passwords: two networks.
// uses-cert: stamp GOLD 0724-239A-883D-DF6A
boot::SavedNetwork keyed(CredentialOrigin origin, const char* words)
{
    return {*boot::WifiCredentials::create("home-net", words), origin};
}

/// The production and the safe network with different passwords, the
/// production one heard stronger.
// uses-cert: stamp GOLD 4C4D-1133-618E-415B
class RefusedPasswordTest : public ::testing::Test {
protected:
    /// Says why the join of one of them failed.
    // uses-cert: stamp GOLD 00EE-D01B-6E3E-0FD0
    void fail(std::size_t which, boot::JoinFailureCause cause)
    {
        chooser_.noteFailure({both_.at(which).credentials, cause});
    }

    /// The choice with both heard.
    // uses-cert: stamp GOLD 9289-14DF-8FDF-EAC2
    [[nodiscard]] std::optional<CredentialOrigin> chosen() const
    {
        return chooser_.choose(both_, heard_);
    }

    const std::array<boot::SavedNetwork, 2> both_{
        keyed(CredentialOrigin::Production, "first-network-words"),
        keyed(CredentialOrigin::SafeCopy, "other-network-words")};
    const std::array<boot::HeardNetwork, 2> heard_{
        boot::HeardNetwork{CredentialOrigin::Production, kHeardStrong},
        boot::HeardNetwork{CredentialOrigin::SafeCopy, kHeardWeak}};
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

/// The next choice after a refused password is the other heard network, and
/// after that one refuses too, the first again.
// uses-cert: stamp GOLD D031-CA3D-4394-7612
TEST_F(RefusedPasswordTest, RefusedNetworksAlternate)
{
    fail(0, boot::JoinFailureCause::Authentication);
    EXPECT_EQ(chosen(), CredentialOrigin::SafeCopy);
    fail(1, boot::JoinFailureCause::Authentication);
    EXPECT_EQ(chosen(), CredentialOrigin::Production);
    fail(0, boot::JoinFailureCause::Authentication);
    EXPECT_EQ(chosen(), CredentialOrigin::SafeCopy);
}

/// A network not found, or lost, does not count.
// uses-cert: stamp GOLD E97E-6019-2065-0674
TEST_F(RefusedPasswordTest, OtherFailuresDoNotCount)
{
    fail(0, boot::JoinFailureCause::NoNetwork);
    fail(0, boot::JoinFailureCause::Other);
    EXPECT_EQ(chosen(), CredentialOrigin::Production);
}

/// A failure that is not a refusal keeps the last refusal.
// uses-cert: stamp GOLD 2EC9-C1B7-E8DE-7558
TEST_F(RefusedPasswordTest, ALaterLossKeepsTheRefusal)
{
    fail(0, boot::JoinFailureCause::Authentication);
    fail(1, boot::JoinFailureCause::NoNetwork);
    EXPECT_EQ(chosen(), CredentialOrigin::SafeCopy);
}

/// The only heard network is tried even when it refused.
// uses-cert: stamp GOLD 06B3-1B6B-9278-1381
TEST_F(RefusedPasswordTest, TheOnlyHeardIsTriedAgain)
{
    fail(0, boot::JoinFailureCause::Authentication);
    const std::array<boot::HeardNetwork, 1> alone{heard_.at(0)};
    EXPECT_EQ(chooser_.choose(both_, alone), CredentialOrigin::Production);
}

/// A new password saved for the refused network is not held against it.
// uses-cert: stamp GOLD 3D4D-4719-FF31-66BB
TEST_F(RefusedPasswordTest, ANewPasswordIsTried)
{
    chooser_.noteFailure(
        {keyed(CredentialOrigin::Production, "older-network-words")
             .credentials,
         boot::JoinFailureCause::Authentication});
    EXPECT_EQ(chosen(), CredentialOrigin::Production);
}
