// uses-cert: stamp-file GOLD C3C6-4040-171B-89FF
/// @file
/// Port to the saved Bluetooth speaker.
#pragma once

#include <expected>
#include <optional>

#include "api/bluetooth_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The speaker the device reconnects to. Every call answers within
/// kPortReplyTimeoutMs and works with the module off.
// uses-cert: stamp GOLD 6981-D459-B1F7-C9D0
class IBluetoothSpeakerStore {
public:
    /// Lets the concrete port release its resources.
    virtual ~IBluetoothSpeakerStore() = default;

    /// The saved speaker, nothing when none is. It changes nothing.
    [[nodiscard]] virtual std::expected<std::optional<BtSpeaker>,
                                        PortFailure>
    saved() const = 0;
};

}  // namespace api
