// uses-cert: stamp-file GOLD 7862-9959-C27C-D447
/// @file
/// A scan permit the test opens and closes.
#pragma once

#include "boot/join_plan.hpp"

namespace boot_shell_test {

/// Allows a scan when told so.
// uses-cert: stamp GOLD B0BB-17EB-79E0-0141
class FakeScanPermit final : public boot::IScanPermit {
public:
    /// What the permit answers.
    bool allowed = true;

    /// What the test set.
    // uses-cert: stamp GOLD D018-13DA-2384-3087
    [[nodiscard]] bool scanAllowed() const override { return allowed; }
};

}  // namespace boot_shell_test
