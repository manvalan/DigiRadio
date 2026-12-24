// uses-cert: stamp-file GOLD CE27-2632-5B84-DACE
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

// uses-cert: stamp GOLD 2ED8-5014-72DF-C1FF
TEST(JoinedNetworkRecord, KeepsTheLastNetwork)
{
    boot::JoinedNetworkRecord record;

    record.keep(named("first"));
    record.keep(named("second"));

    ASSERT_TRUE(record.credentials().has_value());
    EXPECT_EQ(record.credentials()->ssid(), "second");
}

// uses-cert: stamp GOLD 0E12-AADE-908F-9E34
TEST(JoinedNetworkRecord, EveryKeepIsANewGeneration)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"));
    const auto first = record.generation();

    record.keep(named("net"));

    EXPECT_NE(record.generation(), first);
}

// uses-cert: stamp GOLD CDD7-9FA5-6321-248C
TEST(JoinedNetworkRecord, ForgetsTheNetwork)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"));

    record.forget();

    EXPECT_FALSE(record.credentials().has_value());
}
