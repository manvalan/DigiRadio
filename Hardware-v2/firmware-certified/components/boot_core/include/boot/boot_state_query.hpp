// uses-cert: stamp-file GOLD 94E6-6DC0-7700-77C1
/// @file
/// Read-only query of the state of the running image, as the OTA state of
/// the board reports it.
#pragma once

namespace boot {

/// Where the running image stands. Only a Valid image is confirmed.
enum class BootImageState {
    PendingVerify,
    Valid,
    Other
};

/// Query of the state of the running image. Reading it changes no image.
// uses-cert: stamp GOLD FF3E-43C6-E1ED-C72D
class IBootStateQuery {
public:
    /// Lets the concrete query release its resources.
    virtual ~IBootStateQuery() = default;

    /// State of the running image, read without any change.
    [[nodiscard]] virtual BootImageState runningState() const noexcept = 0;
};

}  // namespace boot
