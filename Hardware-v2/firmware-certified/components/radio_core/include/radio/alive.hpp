// uses-cert: stamp-file GOLD 04DB-CFDE-73C3-8802
/// @file
/// Sign of life of the radio task.
#pragma once

namespace radio {

/// Told after every command and every pause of a long wait, so that a
/// watchdog can see the task is alive.
/// The composition adapts it to the heartbeat monitor of the board.
// uses-cert: stamp GOLD BD9F-9B01-DFC5-19DA
class IAlive {
public:
    /// Lets the concrete listener release its resources.
    virtual ~IAlive() = default;

    /// The task is alive now.
    virtual void beat() = 0;
};

}  // namespace radio
