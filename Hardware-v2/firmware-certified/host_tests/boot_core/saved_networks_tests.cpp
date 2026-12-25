// uses-cert: stamp-file GOLD ED20-A144-837D-141E
/// @file
/// Host tests of the list of the saved networks: both namespaces, no
/// duplicates, a failed read keeps the other, and the network in use.

#include <expected>
#include <string>

#include <gtest/gtest.h>

#include "boot/saved_networks.hpp"
#include "mirror_fakes.hpp"

namespace {

using boot::CredentialOrigin;

/// Words saved for the older network.
constexpr char kOldWords[] = "older-network-words";

/// Words saved for the newer network.
constexpr char kNewWords[] = "changed-network-word";

/// A network with this name and these words.
// uses-cert: stamp GOLD 1602-D7AB-70A4-50BE
boot::WifiCredentials network(const char* ssid, const char* words)
{
    return *boot::WifiCredentials::create(ssid, words);
}

/// The two namespaces and the list over them.
// uses-cert: stamp GOLD 42DE-030C-FB3A-069A
class SavedNetworksTest : public ::testing::Test {
protected:
    /// The name in use, or nothing.
    // uses-cert: stamp GOLD A10B-5384-E245-1AAA
    [[nodiscard]] std::string inUse() const
    {
        const auto read = networks_.read();
        return read ? std::string(read->ssid()) : std::string();
    }

    boot_test::SafeFake prod_;
    boot_test::SafeFake safe_;
    boot::SavedNetworks networks_{prod_, safe_};
};

}  // namespace

/// Both namespaces are listed, the production one first.
// uses-cert: stamp GOLD 1487-0BA3-83B1-8DC1
TEST_F(SavedNetworksTest, ListsBothNamespaces)
{
    prod_.state.stored = network("home-old-net", kOldWords);
    safe_.state.stored = network("home-new-net", kNewWords);
    networks_.reload();
    ASSERT_EQ(networks_.list().size(), 2U);
    EXPECT_EQ(networks_.list()[0].origin, CredentialOrigin::Production);
    EXPECT_EQ(networks_.list()[1].origin, CredentialOrigin::SafeCopy);
    EXPECT_EQ(inUse(), "home-old-net");
}

/// The same name and words are one network, the production one.
// uses-cert: stamp GOLD 7CEB-C263-878D-4500
TEST_F(SavedNetworksTest, DropsADuplicate)
{
    prod_.state.stored = network("home-old-net", kOldWords);
    safe_.state.stored = network("home-old-net", kOldWords);
    networks_.reload();
    ASSERT_EQ(networks_.list().size(), 1U);
    EXPECT_EQ(networks_.list()[0].origin, CredentialOrigin::Production);
}

/// The same name with other words stays: one of the two is wrong.
// uses-cert: stamp GOLD 7D5D-24C5-8A18-E4AB
TEST_F(SavedNetworksTest, KeepsTheSameNameWithOtherWords)
{
    prod_.state.stored = network("home-old-net", kOldWords);
    safe_.state.stored = network("home-old-net", kNewWords);
    networks_.reload();
    EXPECT_EQ(networks_.list().size(), 2U);
}

/// A production namespace that cannot be read leaves the safe network.
// uses-cert: stamp GOLD C9AB-4F0A-B2B0-E59D
TEST_F(SavedNetworksTest, AFailedReadKeepsTheOther)
{
    safe_.state.stored = network("home-new-net", kNewWords);
    networks_.reload();
    ASSERT_EQ(networks_.list().size(), 1U);
    EXPECT_EQ(networks_.list()[0].origin, CredentialOrigin::SafeCopy);
    EXPECT_EQ(inUse(), "home-new-net");
}

/// The selected network is the one in use; a selection that is not stored
/// falls back to the first.
// uses-cert: stamp GOLD 3E98-615C-8DF8-C372
TEST_F(SavedNetworksTest, TheSelectedNetworkIsInUse)
{
    prod_.state.stored = network("home-old-net", kOldWords);
    safe_.state.stored = network("home-new-net", kNewWords);
    networks_.select(CredentialOrigin::SafeCopy);
    EXPECT_EQ(inUse(), "home-new-net");
    safe_.state.stored.reset();
    EXPECT_EQ(inUse(), "home-old-net");
}

/// With nothing stored the reason is given; nothing is written.
// uses-cert: stamp GOLD 1A9F-3EF6-F103-7D3B
TEST_F(SavedNetworksTest, NothingStoredGivesTheReason)
{
    const auto read = networks_.read();
    ASSERT_FALSE(read);
    EXPECT_EQ(read.error(), boot::CredError::SsidMissing);
    EXPECT_EQ(prod_.state.writes + safe_.state.writes, 0);
}

/// A reload picks what was stored since.
// uses-cert: stamp GOLD 8D3F-7BC1-F438-28C0
TEST_F(SavedNetworksTest, AReloadSeesANewNetwork)
{
    networks_.reload();
    EXPECT_TRUE(networks_.list().empty());
    prod_.state.stored = network("home-new-net", kNewWords);
    networks_.reload();
    EXPECT_EQ(networks_.list().size(), 1U);
}
