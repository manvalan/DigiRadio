// uses-cert: stamp-file GOLD C4FD-BC34-3948-B522
/// @file
/// Router of the commands that arrive over the maintenance BLE.
#pragma once

#include <string_view>

#include "ble_maint/ble_command_filter.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_rules.hpp"

namespace ble_maint {

/// The handlers of the commands the BLE channel admits. Those that change the
/// device are the ones the HTTP server runs, so that a command does one thing
/// whatever the channel; the status is the compact one, which fits in a BLE
/// answer. Every one must outlive the router.
// uses-cert: stamp GOLD E229-29C5-AB3D-C979
struct BleEndpoints {
    /// Reports the state of the device in compact form (a GET).
    boot::IEndpoint& status;
    /// Stores new Wi-Fi credentials (a POST).
    boot::IEndpoint& wifiSet;
    /// Restarts the device on the safe image (a POST).
    boot::IEndpoint& safeRestart;
};

/// Runs a command on its endpoint when the BLE filter admits it. A command
/// that the filter denies reaches no endpoint.
// uses-cert: stamp GOLD F401-EEF8-4569-A42B
class BleCommandRouter {
public:
    /// Routes to the given endpoints.
    explicit BleCommandRouter(const BleEndpoints& endpoints) noexcept;

    /// The answer of the endpoint of the command, or a refusal.
    [[nodiscard]] boot::HttpResponse run(commands::CommandId id,
                                         std::string_view body);

private:
    [[nodiscard]] boot::HttpResponse dispatch(commands::CommandId id,
                                              std::string_view body);

    BleEndpoints endpoints_;
    BleCommandFilter filter_;
};

}  // namespace ble_maint
