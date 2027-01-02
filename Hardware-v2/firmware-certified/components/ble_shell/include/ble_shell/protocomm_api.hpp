// uses-cert: stamp-file GOLD 5094-DC9D-E713-8EE6
/// @file
/// Seam over protocomm, the BLE host and the session events: what the
/// maintenance link asks of ESP-IDF, so that its order is tested on the host.
#pragma once

#include <cstdint>
#include <span>

#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/session_gate.hpp"

namespace ble_shell {

/// What a command endpoint needs when protocomm calls it back: the router
/// and the command it stands for.
// uses-cert: stamp GOLD 724F-E329-DF68-3DE6
struct EndpointBinding {
    /// Router that runs the command.
    ble_maint::BleCommandRouter* router;
    /// Command the endpoint stands for.
    commands::CommandId command;
};

/// The SRP salt and verifier of the secure session. protocomm keeps the
/// pointers: the bytes must stay until the instance is destroyed.
// uses-cert: stamp GOLD 3339-503B-0CEE-541E
struct SrpKeys {
    /// Salt of the verifier.
    std::span<const std::uint8_t> salt;
    /// The verifier.
    std::span<const std::uint8_t> verifier;
};

/// What a call of the seam gave.
enum class StepResult : std::uint8_t {
    /// ESP-IDF did it.
    Done,
    /// ESP-IDF returned an error.
    Refused,
};

/// protocomm over NimBLE, one instance at a time. The adapter owns the
/// instance, and it is compiled for the target only.
// uses-cert: stamp GOLD F811-95E1-5239-CCA2
class IProtocommApi {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IProtocommApi() = default;

    /// Creates the protocomm instance; created() tells whether it could.
    virtual void create() = 0;

    /// Whether there is an instance.
    [[nodiscard]] virtual bool created() const = 0;

    /// Starts the BLE stack and the service on the instance.
    [[nodiscard]] virtual StepResult startBle() = 0;

    /// Adds the version endpoint.
    [[nodiscard]] virtual StepResult setVersion() = 0;

    /// Adds the secure session endpoint with the keys.
    [[nodiscard]] virtual StepResult setSecurity(const SrpKeys& keys) = 0;

    /// Adds a command endpoint; the binding must outlive the instance.
    [[nodiscard]] virtual StepResult addEndpoint(const char* name,
                                                 EndpointBinding& binding) = 0;

    /// Reports the ends of the session setups, and the connections that
    /// begin or end, to the gate. It needs the default event loop, not the
    /// instance.
    [[nodiscard]] virtual StepResult registerSessionHandler(
        ble_maint::SessionGate& gate) = 0;

    /// Stops the reports.
    [[nodiscard]] virtual StepResult unregisterSessionHandler() = 0;

    /// Stops the service and the BLE stack.
    [[nodiscard]] virtual StepResult stopBle() = 0;

    /// Frees the instance.
    virtual void destroy() = 0;

    /// Whether the BLE host has synchronised with its controller; only then
    /// may a started stack be stopped.
    [[nodiscard]] virtual bool hostSynced() const = 0;
};

}  // namespace ble_shell
