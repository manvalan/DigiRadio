// uses-cert: stamp-file GOLD 1080-F5FC-B8A8-18AC
/// @file
/// Tests of the reading of the client address.

#include <gtest/gtest.h>

#include <array>
#include <string_view>

#include "bridge_test_constants.hpp"
#include "dsp/net_address.hpp"

namespace dsp::test {
namespace {

// uses-cert: stamp GOLD 62C0-19F8-9239-CC08
TEST(NetAddress, ReadsAUnicastAddress)
{
    EXPECT_EQ(parseIpv4("192.168.1.20"), kBridgePeer);
}

// uses-cert: stamp GOLD C85C-F5B8-09BA-778E
TEST(NetAddress, RefusesAnythingElse)
{
    constexpr auto kBad = std::to_array<std::string_view>({"", "192.168.1",
        "192.168.1.20.1", "192.168.1.256", "192.168..20", "192.168.1.20 ",
        "a.b.c.d", "+1.2.3.4", "0.0.0.0", "224.0.0.1", "255.255.255.255",
        "192.168.1.-1"});
    for (const std::string_view text : kBad) {
        EXPECT_FALSE(parseIpv4(text).has_value()) << text;
    }
}

}  // namespace
}  // namespace dsp::test
