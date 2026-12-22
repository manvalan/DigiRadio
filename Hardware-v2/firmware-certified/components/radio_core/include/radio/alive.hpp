// uses-cert: stamp-file GOLD C3A7-F595-F819-0B75
/// @file
/// Sign of life of the radio task.
#pragma once

namespace radio {

/// Told after every command, so that a watchdog can see the task is alive.
/// The composition adapts it to the heartbeat monitor of the board.
// uses-cert: stamp GOLD 7D3D-4175-7233-1ED7
class IAlive {
public:
    /// Lets the concrete listener release its resources.
    virtual ~IAlive() = default;

    /// The task has just finished a command.
    virtual void beat() = 0;
};

}  // namespace radio
