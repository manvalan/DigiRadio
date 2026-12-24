// uses-cert: stamp-file GOLD 89CD-50E5-71EC-D1D4
/// @file
/// Router of the commands that arrive over the maintenance BLE.
#pragma once

#include <string_view>

#include "ble_maint/ble_command_filter.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_rules.hpp"

namespace ble_maint {

/// The handlers of the Bluetooth commands. A build that does not compose the
/// Bluetooth leaves them null, and they answer that they are not available.
// uses-cert: stamp GOLD 3D88-88EF-91C2-2DA8
struct BleBtEndpoints {
    /// Reports the state of the Bluetooth module (a GET).
    boot::IEndpoint* status = nullptr;
    /// Opens the pairing window (a POST).
    boot::IEndpoint* pair = nullptr;
};

/// The handlers of the commands the BLE channel admits. Those that change the
/// device are the ones the HTTP server runs, so that a command does one thing
/// whatever the channel; the status is the compact one, which fits in a BLE
/// answer. Every one must outlive the router.
// uses-cert: stamp GOLD 2A07-E0C2-292C-EC7A
struct BleEndpoints {
    /// Reports the state of the device in compact form (a GET).
    boot::IEndpoint& status;
    /// Stores new Wi-Fi credentials (a POST).
    boot::IEndpoint& wifiSet;
    /// Restarts the device on the safe image (a POST).
    boot::IEndpoint& safeRestart;
    /// The Bluetooth commands.
    BleBtEndpoints bt{};
};

/// Runs a command on its endpoint when the BLE filter admits it. A command
/// that the filter denies reaches no endpoint.
// uses-cert: stamp GOLD 7248-956E-C4A8-2F29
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
