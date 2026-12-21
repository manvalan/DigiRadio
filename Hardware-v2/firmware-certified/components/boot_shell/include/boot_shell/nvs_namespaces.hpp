// uses-cert: stamp-file GOLD 584E-35A9-91E7-AFF8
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

/// NVS namespace of the values the services keep (stations, playback).
constexpr char kServicesNamespace[] = "dr_svc";

/// True for the namespaces the production writes and erases keys of.
// uses-cert: stamp GOLD EEC5-105C-95EA-CA3D
constexpr bool isProductionNamespace(std::string_view name) noexcept
{
    return name == kBootGuardNamespace || name == kWifiProdNamespace ||
           name == kBleMaintNamespace || name == kServicesNamespace;
}

static_assert(!isProductionNamespace(boot::kSafeWifiNamespace),
              "the production must never write the safe Wi-Fi namespace");
static_assert(std::string_view(kServicesNamespace) !=
                  std::string_view(boot::kSafeWifiNamespace),
              "the services must not share the safe Wi-Fi namespace");

}  // namespace boot_shell
