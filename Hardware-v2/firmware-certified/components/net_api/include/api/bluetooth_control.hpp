// uses-cert: stamp-file GOLD 0369-182E-5FEA-71E9
/// @file
/// Port that drives the Bluetooth module, given by its owner.
#pragma once

#include <expected>

#include "api/bluetooth_views.hpp"
#include "api/port_failure.hpp"
#include "core/quantity.hpp"

namespace api {

/// The commands of the module. Every call but power() answers within
/// kPortReplyTimeoutMs; none powers the analog section and answers
/// AnalogOff with the supply off.
// uses-cert: stamp GOLD 1D77-BD65-F9DB-E0D8
class IBluetoothControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~IBluetoothControl() = default;

    /// Switches the module; it blocks up to the deadline and answers
    /// Timeout past it.
    [[nodiscard]] virtual std::expected<void, PortFailure> power(
        BtPower target, core::Delay<core::ms> deadline) = 0;

    /// Opens or closes the pairing window.
    [[nodiscard]] virtual std::expected<void, PortFailure> pairing(
        PairingRequest request) = 0;

    /// Drops the A2DP connection.
    [[nodiscard]] virtual std::expected<void, PortFailure> disconnect() = 0;

    /// Keeps the attempts of the automatic reconnection.
    [[nodiscard]] virtual std::expected<void, PortFailure> autoReconnect(
        ReconnectAttempts times) = 0;

    /// Keeps the codecs admitted from the next connection.
    [[nodiscard]] virtual std::expected<void, PortFailure> codecs(
        A2dpCodecMask mask) = 0;
};

}  // namespace api
