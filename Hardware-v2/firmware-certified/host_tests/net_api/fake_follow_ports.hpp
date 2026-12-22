// uses-cert: stamp-file GOLD 553B-249B-78D4-1557
/// @file
/// Fakes of the following and signal ports.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/af_follow.hpp"
#include "api/signal_meter.hpp"

namespace api_test {

/// What the following was asked.
// uses-cert: stamp GOLD BD83-7DBA-F01E-CEB2
struct AfCalls {
    /// Counters read.
    std::size_t reads = 0;
    /// Every change asked.
    std::vector<api::AfSettings> changes;
};

/// A following that records what it was asked.
// uses-cert: stamp GOLD 1E60-C93D-8840-C922
class FakeAfFollow final : public api::IAfFollow {
public:
    /// Failure both calls answer, when set.
    std::optional<api::PortFailure> failure;
    /// Counters answered.
    api::AfStatsView view;
    /// The calls received.
    mutable AfCalls calls;

    /// The chosen counters.
    // uses-cert: stamp GOLD AA76-C0F3-B6FF-06B6
    [[nodiscard]] std::expected<api::AfStatsView, api::PortFailure> stats()
        const override
    {
        noteRead();
        if (failure) {
            return std::unexpected(*failure);
        }
        return view;
    }

    /// Records the change.
    // uses-cert: stamp GOLD 5DF0-65B9-5D10-731D
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::AfSettings& settings) override
    {
        calls.changes.push_back(settings);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }

private:
    // uses-cert: stamp GOLD DCD2-E8F8-6042-81E0
    void noteRead() const { ++calls.reads; }
};

/// A meter that answers what the test chose.
// uses-cert: stamp GOLD 5D65-3A80-2505-0B00
class FakeSignalMeter final : public api::ISignalMeter {
public:
    /// Failure the query answers, when set.
    std::optional<api::PortFailure> failure;
    /// Measure answered.
    api::SignalQualityView view;
    /// Queries received.
    mutable std::size_t reads = 0;

    /// The chosen measure.
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    // uses-cert: stamp GOLD 5AE8-A07F-DCDB-72F6
    quality() const override
    {
        noteRead();
        if (failure) {
            return std::unexpected(*failure);
        }
        return view;
    }

private:
    // uses-cert: stamp GOLD 444D-3375-E86F-B70F
    void noteRead() const { ++reads; }
};

}  // namespace api_test
