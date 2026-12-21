// uses-cert: stamp-file GOLD BD36-E245-5AE9-07CC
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

/// True for the namespaces the production writes and erases keys of.
// uses-cert: stamp GOLD DC56-7101-41DB-50D0
constexpr bool isProductionNamespace(std::string_view name) noexcept
{
    return name == kBootGuardNamespace || name == kWifiProdNamespace ||
           name == kBleMaintNamespace;
}

static_assert(!isProductionNamespace(boot::kSafeWifiNamespace),
              "the production must never write the safe Wi-Fi namespace");

}  // namespace boot_shell
