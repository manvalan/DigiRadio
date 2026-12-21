// uses-cert: stamp-file GOLD 3E16-5A47-A803-8CC8
/// @file
/// Diag source that counts the runs and answers what the test scripted.
#pragma once

#include <cstddef>
#include <optional>

#include "api/diag_source.hpp"

namespace api_test {

/// How often the source was run.
// uses-cert: stamp GOLD B57F-335E-D409-4EC8
struct DiagRuns {
    /// Number of runs so far.
    std::size_t count = 0;

    /// Notes one run.
    // uses-cert: stamp GOLD 5AD0-78D3-0799-117C
    void note() { ++count; }
};

/// A source that answers the report, or the failure when one is set.
// uses-cert: stamp GOLD 5B4A-3A30-3112-1823
class FakeDiagSource final : public api::IDiagSource {
public:
    /// Failure the run answers, when set.
    std::optional<api::PortFailure> failure;
    /// Report answered by the run.
    api::DiagReport current;
    /// The runs made so far; the query is noted too.
    mutable DiagRuns runs;

    /// The scripted report.
    [[nodiscard]] std::expected<api::DiagReport, api::PortFailure>
    // uses-cert: stamp GOLD 1903-5B8F-312E-4587
    diagnostics() const override
    {
        runs.note();
        if (failure) {
            return std::unexpected(*failure);
        }
        return current;
    }
};

}  // namespace api_test
