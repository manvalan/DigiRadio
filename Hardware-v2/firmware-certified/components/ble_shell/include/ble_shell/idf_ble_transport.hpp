// uses-cert: stamp-file GOLD 4EE9-21FE-9E86-FDCA
/// @file
/// ESP-IDF implementation of the BLE transport: protocomm over NimBLE, with
/// the SRP secure session (security version 2). Compiled for the target only.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <vector>

#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/ble_transport.hpp"
#include "ble_maint/session_gate.hpp"
#include "ble_shell/ble_transport_constants.hpp"
#include "protocomm.h"
#include "protocomm_ble.h"

namespace ble_shell {

/// What a command endpoint needs when protocomm calls it back: the router
/// and the command it stands for.
// uses-cert: stamp GOLD 4AE8-A3FC-D813-473A
struct EndpointBinding {
    /// Router that runs the command.
    ble_maint::BleCommandRouter* router;
    /// Command the endpoint stands for.
    commands::CommandId command;
};

/// Runs the maintenance link on protocomm. Advertising is switched on by
/// starting the stack and off by stopping it, which also ends any session;
/// protocomm does not let the interval be chosen (it is 160 ms), so the
/// interval of the policy is not applied.
// uses-cert: stamp GOLD 4115-F337-83B8-73E2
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
    void startStack();
    [[nodiscard]] bool configureStack();
    [[nodiscard]] bool addCommandEndpoints();
    void stopStack();

    ble_maint::SessionGate& gate_;
    std::array<EndpointBinding, kBleCommandCount> bindings_;
    std::vector<std::uint8_t> salt_;
    std::vector<std::uint8_t> verifier_;
    std::array<protocomm_ble_name_uuid_t, kBleEndpointCount> names_;
    protocomm_t* pc_ = nullptr;
    bool lastStopClean_ = true;
};

}  // namespace ble_shell
