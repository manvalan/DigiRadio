// uses-cert: stamp-file GOLD F3BD-28AB-1C21-F17C
/// @file
/// Seam over the RTOS signal the long worker waits on.
#pragma once

namespace net_shell {

/// A binary signal: a raise that no one waits for is kept for the next wait.
// uses-cert: stamp GOLD 4EA9-990B-A6D4-D531
class IWorkSignal {
public:
    /// Lets the concrete signal release its resources.
    virtual ~IWorkSignal() = default;

    /// Raises the signal.
    virtual void raise() = 0;

    /// Waits for the signal, however long it takes, and lowers it.
    virtual void wait() = 0;
};

}  // namespace net_shell
