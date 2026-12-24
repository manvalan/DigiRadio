// uses-cert: stamp-file GOLD E075-6774-4E4D-28C9
/// @file
/// A fake of the port that takes a sample of time.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "svc/time_ports.hpp"

namespace api_test {

/// Records the samples offered and answers with the chosen refusal.
// uses-cert: stamp GOLD F9EC-C27E-2FAD-F9F7
class FakeTimeSink final : public svc::ITimeSink {
public:
    /// The samples offered, in order.
    std::vector<svc::TimeSample> offered;
    /// Why the next sample is refused; nothing means it is taken.
    std::optional<svc::SyncRefusal> refusal;

    /// Records the sample and answers.
    // uses-cert: stamp GOLD 8E99-EA26-CBB7-C6D1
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
