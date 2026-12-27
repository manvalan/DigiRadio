// uses-cert: stamp-file GOLD DC09-68B1-5BBF-4472
/// @file
/// ESP-IDF implementation of the BLE transport. Compiled for the target only.
#pragma once

#include <expected>

#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/ble_transport.hpp"
#include "ble_maint/session_gate.hpp"
#include "ble_shell/idf_protocomm_api.hpp"
#include "ble_shell/protocomm_link.hpp"

namespace ble_shell {

/// The protocomm link over the adapter of ESP-IDF, which it owns.
// uses-cert: stamp GOLD 55D2-5724-938C-9C21
class IdfBleTransport final : public ble_maint::IBleTransport {
public:
    /// Runs commands through the router and reports sessions to the gate;
    /// both must outlive the transport.
    IdfBleTransport(ble_maint::BleCommandRouter& router,
                    ble_maint::SessionGate& gate) noexcept;

    /// Keeps the record and starts the stack.
    [[nodiscard]] std::expected<void, ble_maint::TransportError> start(
        const ble_maint::PasswordRecord& record) override;

    /// Off stops the stack; any other mode starts it when it is stopped, and
    /// fails when it does not come up.
    [[nodiscard]] std::expected<void, ble_maint::TransportError> advertise(
        ble_maint::AdvertisingMode mode,
        core::Delay<core::ms> interval) override;

    /// Stops the stack.
    void stop() override;

    /// Whether the last stop of the stack gave no error.
    [[nodiscard]] bool stoppedCleanly() const noexcept;

private:
    IdfProtocommApi api_;
    ProtocommLink link_;
};

}  // namespace ble_shell
