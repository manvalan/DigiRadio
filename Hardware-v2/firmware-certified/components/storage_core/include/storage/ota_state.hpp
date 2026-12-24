// uses-cert: stamp-file GOLD 1317-61EC-A618-9C04
/// @file
/// Whether a firmware update is being received: nothing mounts or formats
/// meanwhile.
#pragma once

#include <cstdint>

namespace storage {

/// State of the over-the-air update.
enum class OtaActivity : std::uint8_t {
    /// No update is being received.
    Idle,
    /// An update is being received.
    Running,
};

/// Tells the filesystem about an update. Any task may ask.
// uses-cert: stamp GOLD F419-C490-F531-D495
class IOtaState {
public:
    /// Implementations are released through this interface.
    virtual ~IOtaState() = default;

    /// What the update is doing now. A query only.
    [[nodiscard]] virtual OtaActivity activity() const = 0;
};

}  // namespace storage
