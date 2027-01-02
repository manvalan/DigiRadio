// uses-cert: stamp-file GOLD ECB7-96BD-E257-A36C
/// @file
/// The maintenance link over the protocomm seam: the order in which the
/// stack is set up and taken down.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <vector>

#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/ble_transport.hpp"
#include "ble_maint/session_gate.hpp"
#include "ble_shell/ble_transport_constants.hpp"
#include "ble_shell/protocomm_api.hpp"

namespace ble_shell {

/// Runs the maintenance link on protocomm. Advertising is switched on by
/// starting the stack and off by stopping it, which also ends any session;
/// protocomm does not let the interval be chosen (it is 160 ms), so the
/// interval of the policy is not applied.
///
/// The session handler is registered before the BLE starts: without the
/// event loop the BLE is not started. A started stack is never stopped before
/// the host has synchronised, which panics: the stop is left to a later call.
/// A stopped stack ends any session on it, and the gate is told so.
// uses-cert: stamp GOLD 7461-05A3-E1B7-1763
class ProtocommLink final : public ble_maint::IBleTransport {
public:
    /// Runs commands through the router and reports sessions to the gate;
    /// all three must outlive the link.
    ProtocommLink(IProtocommApi& api, ble_maint::BleCommandRouter& router,
                  ble_maint::SessionGate& gate) noexcept;

    /// Keeps the record and starts the stack. Fails while a stack that
    /// cannot be stopped yet is up.
    [[nodiscard]] std::expected<void, ble_maint::TransportError> start(
        const ble_maint::PasswordRecord& record) override;

    /// Off stops the stack, or answers NotReady; any other mode starts it
    /// when it is stopped, and fails when it does not come up.
    [[nodiscard]] std::expected<void, ble_maint::TransportError> advertise(
        ble_maint::AdvertisingMode mode,
        core::Delay<core::ms> interval) override;

    /// Stops the stack when the host has synchronised; else it stays for a
    /// later call.
    void stop() override;

    /// Whether the last stop of the stack gave no error.
    [[nodiscard]] bool stoppedCleanly() const noexcept;

private:
    /// What runs on the seam.
    enum class Stage : std::uint8_t {
        /// Nothing.
        Down,
        /// The stack, set up in full.
        Up,
        /// The stack, with a step of its setup refused.
        Unfinished,
    };

    [[nodiscard]] std::expected<void, ble_maint::TransportError> startStack();
    void release();
    void abandon();
    [[nodiscard]] bool configureStack();
    [[nodiscard]] bool addCommandEndpoints();
    void stopStack();

    IProtocommApi& api_;
    ble_maint::SessionGate& gate_;
    std::array<EndpointBinding, kBleCommandCount> bindings_;
    std::vector<std::uint8_t> salt_;
    std::vector<std::uint8_t> verifier_;
    Stage stage_ = Stage::Down;
    bool lastStopClean_ = true;
};

}  // namespace ble_shell
