// uses-cert: stamp-file GOLD D51C-39FD-6782-C70F
/// @file
/// Read-only source of the self-test checks of the running board.
#pragma once

#include "boot/self_test_report.hpp"

namespace boot {

/// Reads the outcome of the self-test checks. A read changes nothing.
// uses-cert: stamp GOLD 2A7A-E990-0E42-1D81
class ISelfTestSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~ISelfTestSource() = default;

    /// Outcome of every check at the moment of the read.
    [[nodiscard]] virtual SelfTestReport report() const = 0;
};

}  // namespace boot
