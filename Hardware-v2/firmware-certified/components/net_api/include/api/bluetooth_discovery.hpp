// uses-cert: stamp-file GOLD 0F7A-52AB-9B70-0069
/// @file
/// Port that searches and connects Bluetooth speakers, given by the owner of
/// the module.
#pragma once

#include <expected>
#include <vector>

#include "api/bluetooth_views.hpp"
#include "api/port_failure.hpp"
#include "core/quantity.hpp"

namespace api {

/// The long operations of the module. Each blocks up to its deadline and
/// answers Timeout past it; none powers the analog section, and each answers
/// AnalogOff with the supply off.
// uses-cert: stamp GOLD 8EC7-A5B0-8299-142A
class IBluetoothDiscovery {
public:
    /// Lets the concrete port release its resources.
    virtual ~IBluetoothDiscovery() = default;

    /// The devices heard while listening.
    [[nodiscard]] virtual std::expected<std::vector<BtScanHit>, PortFailure>
    scan(BtScanDuration duration, core::Delay<core::ms> deadline) = 0;

    /// Connects a speaker, saving it when asked.
    [[nodiscard]] virtual std::expected<void, PortFailure> connect(
        const BtConnectRequest& request, core::Delay<core::ms> deadline) = 0;

    /// Connects the saved speaker; NotFound when none is saved.
    [[nodiscard]] virtual std::expected<void, PortFailure> reconnect(
        core::Delay<core::ms> deadline) = 0;
};

}  // namespace api
