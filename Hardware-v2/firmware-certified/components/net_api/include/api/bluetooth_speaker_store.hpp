// uses-cert: stamp-file GOLD 1711-4084-6E76-8EDE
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
// uses-cert: stamp GOLD 380D-01B4-1DC3-5DE9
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
