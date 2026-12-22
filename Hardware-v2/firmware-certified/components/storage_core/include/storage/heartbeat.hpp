// uses-cert: stamp-file GOLD 9660-DC40-E2EE-C7A1
/// @file
/// The sign of life a long work of the storage gives between its steps.
#pragma once

namespace storage {

/// Tells the supervisor that the task doing the work is not stuck.
// uses-cert: stamp GOLD 824C-2E77-DAED-4885
class IHeartbeat {
public:
    /// Lets the concrete object release its resources.
    virtual ~IHeartbeat() = default;

    /// Records that the calling task is alive now.
    virtual void beat() = 0;
};

}  // namespace storage
