// uses-cert: stamp-file GOLD 5AEC-D6E9-1DC6-4CD0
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
// uses-cert: stamp GOLD CDFB-6639-3CDC-3709
class IOtaState {
public:
    /// Implementations are released through this interface.
    virtual ~IOtaState() = default;

    /// What the update is doing now. A query only.
    [[nodiscard]] virtual OtaActivity activity() const = 0;
};

}  // namespace storage
