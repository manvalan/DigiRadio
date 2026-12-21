// uses-cert: stamp-file GOLD 9659-303B-49E0-B87F
/// @file
/// Condition that tells a periodic loop whether to run another period.
#pragma once

namespace boot {

/// Stop condition of a periodic loop. It is injected, so that a loop never
/// runs forever by construction: the board decides it, the tests fake it.
// uses-cert: stamp GOLD EE9E-15D0-EF09-51C7
class IRunCondition {
public:
    /// Lets the concrete condition release its resources.
    virtual ~IRunCondition() = default;

    /// True while the loop must run another period.
    [[nodiscard]] virtual bool keepRunning() const = 0;
};

}  // namespace boot
