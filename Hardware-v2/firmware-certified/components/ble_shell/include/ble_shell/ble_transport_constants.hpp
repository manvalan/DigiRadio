// uses-cert: stamp-file GOLD 442B-37FA-283A-C049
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

/// Characteristic UUIDs of the four endpoints.
constexpr std::uint16_t kSessionUuid = 0xFF51;
constexpr std::uint16_t kStatusUuid = 0xFF52;
constexpr std::uint16_t kWifiSetUuid = 0xFF53;
constexpr std::uint16_t kSafeRestartUuid = 0xFF54;

/// Number of endpoints the service exposes.
constexpr std::size_t kBleEndpointCount = 4;

}  // namespace ble_shell
