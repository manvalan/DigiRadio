// uses-cert: stamp-file GOLD 68DA-2B3A-5D63-EDEE
/// @file
/// Fakes shared by the host tests of the peripheral checks.
#pragma once

#include <array>
#include <string_view>

#include "diag/diag_check.hpp"
#include "diag/diag_checks.hpp"
#include "diag/diag_registry.hpp"

namespace diag_test {

/// The reads a fake check has served.
// uses-cert: stamp GOLD 7452-D45D-28BB-3601
struct ReadCount {
    /// Number of reads so far.
    int reads = 0;

    /// Counts one read.
    // uses-cert: stamp GOLD 2E87-B899-4CE3-C587
    void noteRead() noexcept { ++reads; }
};

/// A check whose reading the test changes, and that counts its reads.
// uses-cert: stamp GOLD 95ED-5D41-BDD8-8E33
class FakeCheck final : public diag::IDiagCheck {
public:
    /// What the next read returns.
    diag::Outcome outcome = diag::Outcome::Passed;
    /// Words the next read returns.
    std::string_view detail = "ok";
    /// The reads served; the query is noted too.
    mutable ReadCount count;

    /// The reading the test chose.
    // uses-cert: stamp GOLD 8470-183E-C262-F938
    [[nodiscard]] diag::Reading read() const override
    {
        count.noteRead();
        return diag::makeReading(outcome, detail);
    }
};

/// One passing check for every expected peripheral, and their registry.
// uses-cert: stamp GOLD 9DE0-73B2-5758-A991
struct FilledRegistry {
    /// Registers every check but the one at the skipped position.
    // uses-cert: stamp GOLD 37DF-2A29-D70C-9099
    explicit FilledRegistry(
        std::size_t skipped = diag::kPeripheralCheckCount)
    {
        for (std::size_t at = 0; at < checks.size(); ++at) {
            if (at != skipped) {
                static_cast<void>(
                    registry.add(diag::kExpectedChecks[at], checks[at]));
            }
        }
    }

    /// The checks, in the order of the expected list.
    std::array<FakeCheck, diag::kPeripheralCheckCount> checks{};
    /// The registry they are registered in.
    diag::DiagRegistry registry;
};

}  // namespace diag_test
