// uses-cert: stamp-file GOLD F35F-FDB1-FFB7-A7FF
/// @file
/// Condition that tells a periodic loop whether to run another period.
#pragma once

namespace boot {

/// Stop condition of a periodic loop. It is injected, so that a loop never
/// runs forever by construction: the board decides it, the tests fake it.
// uses-cert: stamp GOLD 4A9A-6381-8C9C-729D
class IRunCondition {
public:
    /// Lets the concrete condition release its resources.
    virtual ~IRunCondition() = default;

    /// True while the loop must run another period.
    [[nodiscard]] virtual bool keepRunning() const = 0;
};

}  // namespace boot
