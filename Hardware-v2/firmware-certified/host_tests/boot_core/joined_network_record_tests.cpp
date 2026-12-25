// uses-cert: stamp-file GOLD 3E9E-72B7-D900-5594
/// @file
/// Tests of the record of the last accepted join.
#include <gtest/gtest.h>

#include "boot/joined_network_record.hpp"

namespace {

/// An open network of the given name.
// uses-cert: stamp GOLD 3772-C720-810C-73FE
boot::WifiCredentials named(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid, "");
}

}  // namespace

// uses-cert: stamp GOLD 8806-B2A1-621A-E0B1
TEST(JoinedNetworkRecord, StartsEmpty)
{
    const boot::JoinedNetworkRecord record;

    EXPECT_FALSE(record.credentials().has_value());
}

// uses-cert: stamp GOLD C8CF-5ED5-004F-190B
TEST(JoinedNetworkRecord, KeepsTheLastNetwork)
{
    boot::JoinedNetworkRecord record;

    record.keep(named("first"), boot::LinkAtJoin::Down);
    record.keep(named("second"), boot::LinkAtJoin::Down);

    ASSERT_TRUE(record.credentials().has_value());
    EXPECT_EQ(record.credentials()->ssid(), "second");
}

// uses-cert: stamp GOLD 6EC6-819A-89F0-A3F6
TEST(JoinedNetworkRecord, EveryKeepIsANewGeneration)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"), boot::LinkAtJoin::Down);
    const auto first = record.generation();

    record.keep(named("net"), boot::LinkAtJoin::Down);

    EXPECT_NE(record.generation(), first);
}

// uses-cert: stamp GOLD DF99-90F8-FB28-89BE
TEST(JoinedNetworkRecord, ForgetsTheNetwork)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"), boot::LinkAtJoin::Down);

    record.forget();

    EXPECT_FALSE(record.credentials().has_value());
}

/// The link that was up when the join was asked proves nothing about it.
// uses-cert: stamp GOLD 6CAF-D69D-DABE-C0E4
TEST(JoinedNetworkRecord, AJoinMadeWhileUpIsProvenOnlyAfterADrop)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"), boot::LinkAtJoin::Up);
    EXPECT_FALSE(record.proven());

    record.sawLinkDown();
    EXPECT_TRUE(record.proven());

    record.keep(named("net"), boot::LinkAtJoin::Up);
    EXPECT_FALSE(record.proven());
    record.keep(named("net"), boot::LinkAtJoin::Down);
    EXPECT_TRUE(record.proven());
}
