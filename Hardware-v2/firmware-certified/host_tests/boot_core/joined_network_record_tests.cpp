// uses-cert: stamp-file GOLD 3778-3485-BF32-9199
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

// uses-cert: stamp GOLD DEAC-0D62-CFDD-1FC2
TEST(JoinedNetworkRecord, KeepsTheLastNetwork)
{
    boot::JoinedNetworkRecord record;

    record.keep(named("first"));
    record.keep(named("second"));

    ASSERT_TRUE(record.credentials().has_value());
    EXPECT_EQ(record.credentials()->ssid(), "second");
}

// uses-cert: stamp GOLD 2E7B-5893-8D70-8039
TEST(JoinedNetworkRecord, EveryKeepIsANewGeneration)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"));
    const auto first = record.generation();

    record.keep(named("net"));

    EXPECT_NE(record.generation(), first);
}

// uses-cert: stamp GOLD 1D4E-8712-5214-440F
TEST(JoinedNetworkRecord, ForgetsTheNetwork)
{
    boot::JoinedNetworkRecord record;
    record.keep(named("net"));

    record.forget();

    EXPECT_FALSE(record.credentials().has_value());
}
