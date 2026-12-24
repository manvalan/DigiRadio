// uses-cert: stamp-file GOLD 7CD6-EA41-916D-2F8A
/// @file
/// The sign of life a long work of the storage gives between its steps.
#pragma once

namespace storage {

/// Tells the supervisor that the task doing the work is not stuck.
// uses-cert: stamp GOLD 4071-E03D-DCEF-4CF0
class IHeartbeat {
public:
    /// Lets the concrete object release its resources.
    virtual ~IHeartbeat() = default;

    /// Records that the calling task is alive now.
    virtual void beat() = 0;
};

}  // namespace storage
