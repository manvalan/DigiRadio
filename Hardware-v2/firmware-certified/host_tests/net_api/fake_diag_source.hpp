// uses-cert: stamp-file GOLD D9D7-7A0C-D6A7-0666
/// @file
/// Diag source that counts the runs and answers what the test scripted.
#pragma once

#include <cstddef>
#include <optional>

#include "api/diag_source.hpp"

namespace api_test {

/// How often the source was run.
// uses-cert: stamp GOLD 4A81-63F3-3166-1FCE
struct DiagRuns {
    /// Number of runs so far.
    std::size_t count = 0;

    /// Notes one run.
    // uses-cert: stamp GOLD 133D-40E6-2188-A588
    void note() { ++count; }
};

/// A source that answers the report, or the failure when one is set.
// uses-cert: stamp GOLD 8F0B-98D7-5545-605D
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
    // uses-cert: stamp GOLD 0083-9D1A-0060-47B3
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
