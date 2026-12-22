// uses-cert: stamp-file GOLD 6B8D-587A-2702-4CA2
/// @file
/// A fake of the port that takes a sample of time.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "svc/time_ports.hpp"

namespace api_test {

/// Records the samples offered and answers with the chosen refusal.
// uses-cert: stamp GOLD E454-2BC9-A679-3FCD
class FakeTimeSink final : public svc::ITimeSink {
public:
    /// The samples offered, in order.
    std::vector<svc::TimeSample> offered;
    /// Why the next sample is refused; nothing means it is taken.
    std::optional<svc::SyncRefusal> refusal;

    /// Records the sample and answers.
    // uses-cert: stamp GOLD E7DC-0454-9E63-EE49
    [[nodiscard]] std::expected<void, svc::SyncRefusal> offer(
        const svc::TimeSample& sample) override
    {
        offered.push_back(sample);
        if (refusal) {
            return std::unexpected(*refusal);
        }
        return {};
    }
};

}  // namespace api_test
