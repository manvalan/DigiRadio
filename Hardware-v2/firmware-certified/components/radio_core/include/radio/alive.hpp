// uses-cert: stamp-file GOLD 9278-B081-4E7A-5AC3
/// @file
/// Sign of life of the radio task.
#pragma once

namespace radio {

/// Told after every command and every pause of a long wait, so that a
/// watchdog can see the task is alive.
/// The composition adapts it to the heartbeat monitor of the board.
// uses-cert: stamp GOLD F037-F29B-2C23-72A5
class IAlive {
public:
    /// Lets the concrete listener release its resources.
    virtual ~IAlive() = default;

    /// The task is alive now.
    virtual void beat() = 0;
};

}  // namespace radio
