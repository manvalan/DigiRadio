// uses-cert: stamp-file GOLD E3BA-FA8F-EF90-C117
/// @file
/// The NVS namespaces the production may write. The namespace of the safe
/// firmware is never in this list: the production only reads it.
#pragma once

#include <algorithm>
#include <array>
#include <string_view>

#include "boot/partition_constants.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

/// NVS namespace of the Wi-Fi credentials the production stores itself.
constexpr char kWifiProdNamespace[] = "wifi_prod";

/// NVS namespace of the maintenance-link password record.
constexpr char kBleMaintNamespace[] = "ble_maint";

/// NVS namespace of the preferences of the platform.
constexpr char kPlatformNamespace[] = "platform";

/// NVS namespace of the values the services keep (stations, playback).
constexpr char kServicesNamespace[] = "dr_svc";

/// NVS namespace of the calibration of the radio board.
constexpr char kRadioNamespace[] = "dr_radio";

/// NVS namespace of the Bluetooth output (the saved speaker).
constexpr char kBluetoothNamespace[] = "dr_bt";

/// NVS namespace of the record of the installer of the recovery image.
constexpr char kRecoveryInstallNamespace[] = "recovery_inst";

/// The namespaces the production writes and erases keys of.
constexpr auto kProductionNamespaces = std::to_array<std::string_view>(
    {kBootGuardNamespace, kWifiProdNamespace, kBleMaintNamespace,
     kServicesNamespace, kPlatformNamespace, kRadioNamespace,
     kBluetoothNamespace, kBoardApNamespace, kRecoveryInstallNamespace});

/// True for the namespaces the production writes and erases keys of.
// uses-cert: stamp GOLD E9C1-8728-488F-A487
constexpr bool isProductionNamespace(std::string_view name) noexcept
{
    return std::ranges::find(kProductionNamespaces, name) !=
           kProductionNamespaces.end();
}

static_assert(!isProductionNamespace(boot::kSafeWifiNamespace),
              "the production must never write the safe Wi-Fi namespace");
static_assert(std::string_view(kRadioNamespace) !=
                  std::string_view(boot::kSafeWifiNamespace),
              "the radio must not share the safe Wi-Fi namespace");
static_assert(std::string_view(kBluetoothNamespace) !=
                  std::string_view(boot::kSafeWifiNamespace),
              "the Bluetooth must not share the safe Wi-Fi namespace");
static_assert(std::string_view(kRecoveryInstallNamespace) !=
                  std::string_view(boot::kSafeWifiNamespace),
              "the installer must not share the safe Wi-Fi namespace");
static_assert(std::string_view(kServicesNamespace) !=
                  std::string_view(boot::kSafeWifiNamespace),
              "the services must not share the safe Wi-Fi namespace");

}  // namespace boot_shell
