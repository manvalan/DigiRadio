// uses-cert: stamp-file GOLD D61A-AF33-4C18-4879
/// @file
/// Tests of the reading of the client address.

#include <gtest/gtest.h>

#include <array>
#include <string_view>

#include "bridge_test_constants.hpp"
#include "dsp/net_address.hpp"

namespace dsp::test {
namespace {

// uses-cert: stamp GOLD 37BF-1F4C-523F-7C61
TEST(NetAddress, ReadsAUnicastAddress)
{
    EXPECT_EQ(parseIpv4("192.168.1.20"), kBridgePeer);
}

// uses-cert: stamp GOLD F2DC-75D9-DE2F-C75D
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
