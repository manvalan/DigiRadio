// uses-cert: stamp-file GOLD CAB2-4F45-A855-F6E0
/// @file
/// Names and identifiers of the maintenance BLE service.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace ble_shell {

/// Name the board advertises under.
constexpr char kBleDeviceName[] = "DigiRadio-MAINT";

/// 128-bit UUID of the maintenance service, least significant byte first.
constexpr std::array<std::uint8_t, 16> kBleServiceUuid = {
    0x6d, 0x61, 0x69, 0x6e, 0x74, 0x2d, 0x64, 0x69,
    0x67, 0x69, 0x72, 0x61, 0x64, 0x69, 0x6f, 0x01};

/// Endpoint of the secure session (the SRP exchange of protocomm).
constexpr char kSessionEndpoint[] = "prov-session";

/// Endpoint of the status command.
constexpr char kStatusEndpoint[] = "status";

/// Endpoint of the Wi-Fi settings command.
constexpr char kWifiSetEndpoint[] = "wifi-set";

/// Endpoint of the restart-on-safe command.
constexpr char kSafeRestartEndpoint[] = "safe-restart";

/// Endpoint of the Bluetooth state command.
constexpr char kBtStatusEndpoint[] = "bt-status";

/// Endpoint of the Bluetooth pairing command.
constexpr char kBtPairEndpoint[] = "bt-pair";

/// Endpoint that tells the version and the security, outside the session.
constexpr char kProtoVersionEndpoint[] = "proto-ver";

/// Answer of proto-ver, as ESPProvision reads it: security 2, and patch 1
/// because the IDF of this build moves the AES-GCM IV at every message.
constexpr char kProtoVersion[] =
    R"({"prov":{"ver":"v1.1","sec_ver":2,"sec_patch_ver":1,"cap":[]}})";

/// Characteristic UUIDs of the endpoints.
constexpr std::uint16_t kProtoVersionUuid = 0xFF50;
constexpr std::uint16_t kSessionUuid = 0xFF51;
constexpr std::uint16_t kStatusUuid = 0xFF52;
constexpr std::uint16_t kWifiSetUuid = 0xFF53;
constexpr std::uint16_t kSafeRestartUuid = 0xFF54;
constexpr std::uint16_t kBtStatusUuid = 0xFF55;
constexpr std::uint16_t kBtPairUuid = 0xFF56;

/// Number of command endpoints the service exposes.
constexpr std::size_t kBleCommandCount = 5;

/// Number of endpoints the service exposes: the commands, the session and
/// the version.
constexpr std::size_t kBleEndpointCount = kBleCommandCount + 2;

/// An endpoint and the UUID of its characteristic.
// uses-cert: stamp GOLD 6D13-0555-348B-778F
struct BleEndpoint {
    /// Name of the endpoint.
    const char* name;
    /// UUID of its characteristic.
    std::uint16_t uuid;
};

/// Every endpoint protocomm has to know before the stack starts.
constexpr std::array<BleEndpoint, kBleEndpointCount> kBleEndpoints{
    {{kProtoVersionEndpoint, kProtoVersionUuid},
     {kSessionEndpoint, kSessionUuid},
     {kStatusEndpoint, kStatusUuid},
     {kWifiSetEndpoint, kWifiSetUuid},
     {kSafeRestartEndpoint, kSafeRestartUuid},
     {kBtStatusEndpoint, kBtStatusUuid},
     {kBtPairEndpoint, kBtPairUuid}}};

/// Names of the command endpoints, reached only inside the secure session,
/// in the order of the bindings.
constexpr auto kCommandNames = std::to_array<const char*>(
    {kStatusEndpoint, kWifiSetEndpoint, kSafeRestartEndpoint,
     kBtStatusEndpoint, kBtPairEndpoint});
static_assert(kCommandNames.size() == kBleCommandCount);

}  // namespace ble_shell
