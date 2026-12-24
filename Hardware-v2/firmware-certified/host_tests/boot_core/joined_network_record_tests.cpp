// uses-cert: stamp-file GOLD 7F89-D3FE-BC04-F115
/// @file
/// Tests of the record of the last accepted join.
#include <gtest/gtest.h>

#include "boot/joined_network_record.hpp"

namespace {

/// An open network of the given name.
// uses-cert: stamp GOLD 9B8E-AFF8-B7AE-836F
boot::WifiCredentials named(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid, "");
}

}  // namespace

// uses-cert: stamp GOLD B8CA-17C7-11CC-5246
TEST(JoinedNetworkRecord, StartsEmpty)
{
    const boot::JoinedNetworkRecord record;

    EXPECT_FALSE(record.credentials().has_value());
}

// uses-cert: stamp GOLD 9B12-4C7A-30EE-0DAA
TEST(JoinedNetworkRecord, KeepsTheLastNetwork)
{
    boot::JoinedNetworkRecord record;

    record.keep(named("first"), boot::LinkAtJoin::Down);
    record.keep(named("second"), boot::LinkAtJoin::Down);

    ASSERT_TRUE(record.credentials().has_value());
    EXPECT_EQ(record.credentials()->ssid(), "second");
}

// uses-cert: stamp GOLD 888B-8D1A-7500-4174
TEST(JoinedNetworkRecord, EveryKeepIsANewGeneration)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"), boot::LinkAtJoin::Down);
    const auto first = record.generation();

    record.keep(named("net"), boot::LinkAtJoin::Down);

    EXPECT_NE(record.generation(), first);
}

// uses-cert: stamp GOLD 5036-22C5-9AAA-23A2
TEST(JoinedNetworkRecord, ForgetsTheNetwork)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"), boot::LinkAtJoin::Down);

    record.forget();

    EXPECT_FALSE(record.credentials().has_value());
}

/// The link that was up when the join was asked proves nothing about it.
// uses-cert: stamp GOLD 8151-7C73-50F5-7392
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
