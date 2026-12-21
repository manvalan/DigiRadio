// uses-cert: stamp-file GOLD 1862-79C1-B0F7-82B2
/// @file
/// Read-only source of the self-test checks of the running board.
#pragma once

#include "boot/self_test_report.hpp"

namespace boot {

/// Reads the outcome of the self-test checks and re-runs them on request.
/// report() changes nothing; recheck() changes the outcome that report()
/// returns afterwards.
// uses-cert: stamp GOLD 346D-C597-DBFC-1699
class ISelfTestSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~ISelfTestSource() = default;

    /// Outcome of every check at the moment of the read.
    [[nodiscard]] virtual SelfTestReport report() const = 0;

    /// Runs every check again at the current uptime. A check that has failed
    /// stays failed: a fault is never cleared inside the confirm cycle.
    virtual void recheck() = 0;
};

}  // namespace boot
