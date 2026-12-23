// uses-cert: stamp-file GOLD 8245-2771-E068-4A77
/// @file
/// Port to the address of the speaker to go back to.
#pragma once

#include <optional>

#include "bt1058/bt_speaker_types.hpp"

namespace bt1058 {

/// Tells the speaker the radio connects to by itself.
// uses-cert: stamp GOLD 3FA1-7D04-829A-3345
class IBtLastSpeaker {
public:
    /// Lets the concrete port release its resources.
    virtual ~IBtLastSpeaker() = default;

    /// Its address; nothing when none is kept or it cannot be read.
    [[nodiscard]] virtual std::optional<BtMac> address() const = 0;
};

}  // namespace bt1058
