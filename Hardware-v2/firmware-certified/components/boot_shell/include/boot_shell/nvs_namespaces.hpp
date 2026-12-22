// uses-cert: stamp-file GOLD 62BC-7163-90D3-DEBC
/// @file
/// The NVS namespaces the production may write. The namespace of the safe
/// firmware is never in this list: the production only reads it.
#pragma once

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

/// NVS namespace of the Bluetooth output.
constexpr char kBtNamespace[] = "dr_bt";

/// True for the namespaces the production writes and erases keys of.
// uses-cert: stamp GOLD 86B3-F752-9C22-9470
constexpr bool isProductionNamespace(std::string_view name) noexcept
{
    return name == kBootGuardNamespace || name == kWifiProdNamespace ||
           name == kBleMaintNamespace || name == kServicesNamespace ||
           name == kPlatformNamespace || name == kRadioNamespace ||
           name == kBtNamespace;
}

static_assert(!isProductionNamespace(boot::kSafeWifiNamespace),
              "the production must never write the safe Wi-Fi namespace");
static_assert(std::string_view(kRadioNamespace) !=
                  std::string_view(boot::kSafeWifiNamespace),
              "the radio must not share the safe Wi-Fi namespace");
static_assert(std::string_view(kServicesNamespace) !=
                  std::string_view(boot::kSafeWifiNamespace),
              "the services must not share the safe Wi-Fi namespace");

}  // namespace boot_shell
