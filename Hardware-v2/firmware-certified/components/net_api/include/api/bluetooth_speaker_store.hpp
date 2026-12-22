// uses-cert: stamp-file GOLD 4E33-215F-1B26-5F57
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
// uses-cert: stamp GOLD E060-CD9E-5C3B-F348
class IBluetoothSpeakerStore {
public:
    /// Lets the concrete port release its resources.
    virtual ~IBluetoothSpeakerStore() = default;

    /// The saved speaker, nothing when none is. It changes nothing.
    [[nodiscard]] virtual std::expected<std::optional<BtSpeaker>,
                                        PortFailure>
    saved() const = 0;

    /// Keeps the speaker in place of the saved one.
    [[nodiscard]] virtual std::expected<void, PortFailure> save(
        const BtSpeaker& speaker) = 0;

    /// Forgets the saved speaker; succeeds when there is none.
    [[nodiscard]] virtual std::expected<void, PortFailure> clear() = 0;
};

}  // namespace api
