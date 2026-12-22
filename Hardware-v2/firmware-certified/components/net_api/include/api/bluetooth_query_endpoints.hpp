// uses-cert: stamp-file GOLD BD5E-DC95-86F9-A7FA
/// @file
/// GET /api/bluetooth/status, paired, a2dp-codec and speaker. Each asks its
/// port for cached values and sends nothing to the module.
#pragma once

#include "api/bluetooth_speaker_store.hpp"
#include "api/bluetooth_state.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/bluetooth/status.
// uses-cert: stamp GOLD 1DFE-8849-4812-DEAD
class BluetoothStatusEndpoint final : public boot::IEndpoint {
public:
    /// Reads the state, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD E20D-D830-37E2-24D1
    BluetoothStatusEndpoint(const IBluetoothState& state,
                            const ICommandGate& gate) noexcept
        : state_(state), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const IBluetoothState& state_;
    const ICommandGate& gate_;
};

/// GET /api/bluetooth/paired.
// uses-cert: stamp GOLD 3500-AD6B-D35B-5021
class PairedDevicesEndpoint final : public boot::IEndpoint {
public:
    /// Reads the state, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD C7A7-C05A-A8D1-EFC8
    PairedDevicesEndpoint(const IBluetoothState& state,
                          const ICommandGate& gate) noexcept
        : state_(state), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const IBluetoothState& state_;
    const ICommandGate& gate_;
};

/// GET /api/bluetooth/a2dp-codec.
// uses-cert: stamp GOLD 96FA-2C1F-DA37-F6E8
class A2dpCodecEndpoint final : public boot::IEndpoint {
public:
    /// Reads the state, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD 05F3-E160-A99A-F9F8
    A2dpCodecEndpoint(const IBluetoothState& state,
                      const ICommandGate& gate) noexcept
        : state_(state), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const IBluetoothState& state_;
    const ICommandGate& gate_;
};

/// GET /api/bluetooth/speaker.
// uses-cert: stamp GOLD 673C-BC95-878A-3798
class SavedSpeakerEndpoint final : public boot::IEndpoint {
public:
    /// Reads the store, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD B249-B785-6427-E555
    SavedSpeakerEndpoint(const IBluetoothSpeakerStore& store,
                         const ICommandGate& gate) noexcept
        : store_(store), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const IBluetoothSpeakerStore& store_;
    const ICommandGate& gate_;
};

}  // namespace api
