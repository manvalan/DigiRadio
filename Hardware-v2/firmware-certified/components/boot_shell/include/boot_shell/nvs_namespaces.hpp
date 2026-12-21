// uses-cert: stamp-file GOLD 8DFD-00F3-73CC-4DBD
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

/// True for the namespaces the production writes and erases keys of.
// uses-cert: stamp GOLD D77F-15ED-8B1E-D1E7
constexpr bool isProductionNamespace(std::string_view name) noexcept
{
    return name == kBootGuardNamespace || name == kWifiProdNamespace ||
           name == kBleMaintNamespace || name == kPlatformNamespace;
}

static_assert(!isProductionNamespace(boot::kSafeWifiNamespace),
              "the production must never write the safe Wi-Fi namespace");

}  // namespace boot_shell
