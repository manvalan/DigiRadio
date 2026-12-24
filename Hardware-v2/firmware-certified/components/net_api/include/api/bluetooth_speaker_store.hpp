// uses-cert: stamp-file GOLD B7E5-1822-4E6B-7F7A
/// @file
/// Port to the saved Bluetooth speaker.
#pragma once

#include <expected>
#include <optional>

#include "api/bluetooth_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The speaker the device reconnects to. It works with the module off:
/// saved() and save() answer within kPortReplyTimeoutMs, clear() may also
/// wait for the module to remove its pairing.
// uses-cert: stamp GOLD 287F-95AC-D1CC-F916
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

    /// Forgets the saved speaker; succeeds when there is none. It then tries
    /// to remove its pairing from the module and says whether it did.
    [[nodiscard]] virtual std::expected<BtUnpairing, PortFailure> clear() = 0;
};

}  // namespace api
