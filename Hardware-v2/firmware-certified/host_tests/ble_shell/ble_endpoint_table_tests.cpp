// uses-cert: stamp-file GOLD FCFE-E1D9-B701-E614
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
// uses-cert: stamp GOLD F58A-0F1A-3560-E70A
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
// uses-cert: stamp GOLD A576-CDB1-E45C-0CBE
TEST(BleEndpointTable, ProtoVerIsListed)
{
    EXPECT_TRUE(isListed("proto-ver"));
}

/// Two endpoints never share a characteristic.
// uses-cert: stamp GOLD 342F-61EA-91BB-9C46
TEST(BleEndpointTable, EveryUuidIsDifferent)
{
    std::set<std::uint16_t> uuids;
    for (const auto& endpoint : ble_shell::kBleEndpoints) {
        uuids.insert(endpoint.uuid);
    }
    EXPECT_EQ(uuids.size(), ble_shell::kBleEndpoints.size());
}

/// Security 2 with the moving IV; no capability: no scan yet.
// uses-cert: stamp GOLD 9D37-F2D0-82F9-8E6F
TEST(BleEndpointTable, VersionAnnouncesSecurityTwoWithPatchOne)
{
    EXPECT_STREQ(ble_shell::kProtoVersion,
                 R"({"prov":{"ver":"v1.1","sec_ver":2,)"
                 R"("sec_patch_ver":1,"cap":[]}})");
}

/// As in IDF, the version is read before any session.
// uses-cert: stamp GOLD 9FEE-98AD-EC55-F80C
TEST(BleEndpointTable, ProtoVerNeedsNoSession)
{
    for (const char* command : ble_shell::kCommandNames) {
        EXPECT_STRNE(command, "proto-ver");
    }
}
