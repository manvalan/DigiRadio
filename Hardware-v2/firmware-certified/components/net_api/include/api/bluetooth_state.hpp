// uses-cert: stamp-file GOLD 6840-0BC6-F653-0534
/// @file
/// Read-only port to the Bluetooth module, given by its owner.
#pragma once

#include <expected>
#include <vector>

#include "api/bluetooth_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// What the module last told. Every call answers within
/// kPortReplyTimeoutMs from cached values: none sends an AT command, changes
/// anything or powers the analog section.
// uses-cert: stamp GOLD CBBC-D003-85E4-3C8B
class IBluetoothState {
public:
    /// Lets the concrete port release its resources.
    virtual ~IBluetoothState() = default;

    /// The module; with the analog section off it says so in `module`.
    [[nodiscard]] virtual std::expected<BtStatusView, PortFailure> status()
        const = 0;

    /// The paired devices.
    [[nodiscard]] virtual std::expected<std::vector<BtDeviceView>,
                                        PortFailure>
    paired() const = 0;

    /// The negotiated codec.
    [[nodiscard]] virtual std::expected<A2dpCodec, PortFailure> codec()
        const = 0;
};

}  // namespace api
