// uses-cert: stamp-file GOLD EA55-9696-EAA7-C806
/// @file
/// Router of the commands that arrive over the maintenance BLE.
#pragma once

#include <string_view>

#include "ble_maint/ble_command_filter.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_rules.hpp"

namespace ble_maint {

/// The handlers of the commands the BLE channel admits. They are the same
/// endpoints the HTTP server runs, so that a command does one thing whatever
/// the channel. Every one must outlive the router.
// uses-cert: stamp GOLD 997E-97AC-F7FD-5243
struct BleEndpoints {
    /// Reports the state of the device (a GET).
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
