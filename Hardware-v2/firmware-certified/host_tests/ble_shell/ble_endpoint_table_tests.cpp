// uses-cert: stamp-file GOLD 57FD-D799-CA45-FFA8
/// @file
/// The endpoints and the version text of the maintenance BLE, as the app
/// that configures the radio reads them.
#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <string>

#include "ble_shell/ble_transport_constants.hpp"

namespace {

/// True when the table holds an endpoint with that name.
// uses-cert: stamp GOLD 574F-E31E-38AE-E18A
bool isListed(const std::string& name)
{
    return std::ranges::any_of(
        ble_shell::kBleEndpoints,
        [&](const ble_shell::BleEndpoint& e) {
            return e.name != nullptr && name == e.name;
        });
}

}  // namespace

/// The app asks proto-ver first: the stack must know it before it starts.
// uses-cert: stamp GOLD 48ED-72D4-6591-0679
TEST(BleEndpointTable, ProtoVerIsListed)
{
    EXPECT_TRUE(isListed("proto-ver"));
}

/// Two endpoints never share a characteristic.
// uses-cert: stamp GOLD 6CB6-DA06-0203-5256
TEST(BleEndpointTable, EveryUuidIsDifferent)
{
    std::set<std::uint16_t> uuids;
    for (const auto& endpoint : ble_shell::kBleEndpoints) {
        uuids.insert(endpoint.uuid);
    }
    EXPECT_EQ(uuids.size(), ble_shell::kBleEndpoints.size());
}

/// Security 2 with the moving IV; no capability: no scan yet.
// uses-cert: stamp GOLD 0888-506B-AD13-4DCE
TEST(BleEndpointTable, VersionAnnouncesSecurityTwoWithPatchOne)
{
    EXPECT_STREQ(ble_shell::kProtoVersion,
                 R"({"prov":{"ver":"v1.1","sec_ver":2,)"
                 R"("sec_patch_ver":1,"cap":[]}})");
}

/// As in IDF, the version is read before any session.
// uses-cert: stamp GOLD 828D-DD0D-CD0A-1243
TEST(BleEndpointTable, ProtoVerNeedsNoSession)
{
    for (const char* command : ble_shell::kCommandNames) {
        EXPECT_STRNE(command, "proto-ver");
    }
}
