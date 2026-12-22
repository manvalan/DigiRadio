// uses-cert: stamp-file GOLD F66A-558D-3190-1AA2
/// @file
/// Seam over the RTOS signal the long worker waits on.
#pragma once

namespace net_shell {

/// A binary signal: a raise that no one waits for is kept for the next wait.
// uses-cert: stamp GOLD FC4A-08E3-CF21-A449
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
